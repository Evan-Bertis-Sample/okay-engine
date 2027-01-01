#include "test_renderer.hpp"

#include <okay/core/asset/asset_util.hpp>
#include <okay/core/engine/engine.hpp>
#include <okay/core/renderer/mesh.hpp>
#include <okay/core/renderer/primitive.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/commands.hpp>
#include <okay/rhi/device.hpp>
#include <okay/rhi/synchronization.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/types.hpp>

#include <GLFW/glfw3.h>
#include <functional>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/random.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <span>

namespace okay {

void TestRenderer::initialize() {
    Failable deviceInit = _device.initialize();

    if (deviceInit.isError()) {
        Engine.logger.error("Failed to initialize renderer! {}", deviceInit.error());
        Engine.shutdown();
        return;
    }

    _resources.depthStencilHandle = _device.createTexture({
        .format = rhi::TextureFormat::D32_SFLOAT_S8_UINT,
        .type = rhi::TextureType::TYPE_2D,
        // TODO : remove coupling of render resolution to surface resolution
        .width = _device.window.width(),
        .height = _device.window.height(),
        .usage = rhi::TextureUsage::DEPTH_STENCIL,
    });

    _resources.colorHandle = _device.createTexture({
        .format = rhi::TextureFormat::RGBA8,
        .type = rhi::TextureType::TYPE_2D,
        // TODO : remove coupling of render resolution to surface resolution
        .width = _device.window.width(),
        .height = _device.window.height(),
        .usage = rhi::TextureUsage::COLOR_ATTACHMENT,
    });

    _resources.commandPool = _device.createCommandPool({
        .numBuffers = MAX_FLAMES_IN_FLIGHT,
        .queueFamilyIndex = 0,  // TODO
    });

    MeshData data = okay::load::engineMeshData("models/teapot.obj");
    // MeshData data = okay::primitives::uvSphere().radiusSet(5.0f).build(
    //     [](const MeshVertex& vertex, const auto &builder) -> MeshVertex {
    //         return {
    //             vertex.position,
    //             vertex.normal,
    //             glm::normalize(glm::ballRand(1.0f)),
    //             vertex.uv
    //         };
    //     }
    // );

    // Vertex buffer
    _resources.vertexBuffer = _device.createBuffer({
        .size = data.vertices.size() * sizeof(MeshVertex),
        .usage = rhi::BufferUsage::VERTEX | rhi::BufferUsage::TRANSFER_DEST |
                 rhi::BufferUsage::DEVICE_ADDRESS,
        .memoryAccess = rhi::BufferMemoryAccess::GPU_ONLY,
    });
    // Index buffer
    _resources.indexBuffer = _device.createBuffer({
        .size = data.indices.size() * sizeof(data.indices[0]),
        .usage = rhi::BufferUsage::INDEX | rhi::BufferUsage::TRANSFER_DEST,
        .memoryAccess = rhi::BufferMemoryAccess::GPU_ONLY,
    });

    _device.immediateSubmit([&](rhi::RenderDevice::ImmediateSubmitContext ctx) {
        std::uint32_t vertexSize = data.vertices.size() * sizeof(MeshVertex);
        std::uint32_t indicesSize = data.indices.size() * sizeof(data.indices[0]);

        rhi::BufferHandle staging = _device.createBuffer({
            .size = vertexSize + indicesSize,
            .usage = rhi::BufferUsage::TRANSFER_SRC | rhi::BufferUsage::TRANSFER_DEST,
            .memoryAccess = rhi::BufferMemoryAccess::CPU_UPLOAD,
        });

        staging->setData<MeshVertex>(data.vertices, 0);
        staging->setData<std::uint32_t>(data.indices, vertexSize);

        ctx.cb.add(rhi::cmd::CopyBuffer{
            .src = *staging,
            .dest = *_resources.vertexBuffer,
            .size = vertexSize,
        });

        ctx.cb.add(rhi::cmd::CopyBuffer{
            .src = *staging,
            .dest = *_resources.indexBuffer,
            .srcOffset = vertexSize,
            .size = indicesSize,
        });
    });

    // per frame resources
    for (std::size_t frameIdx = 0; frameIdx < _frameResources.size(); frameIdx++) {
        _frameResources[frameIdx] = {
            .commandBuffer = _resources.commandPool.getBuffer(frameIdx),
            .fence = _device.createFence(),
            .swapchainSemaphore = _device.createSemaphore(),
        };
    }

    _presentSemaphores.reserve(_device.swapchain.numImages());
    for (std::size_t i = 0; i < _device.swapchain.numImages(); i++) {
        _presentSemaphores.push_back(_device.createSemaphore());
    }

    std::vector<rhi::DescriptorAllocatorDescription::PoolDescription> pools = {
        rhi::DescriptorAllocatorDescription::PoolDescription{
            .type = rhi::DescriptorType::UNIFORM_BUFFER, .poolSize = 10}};

    _descriptorAllocator = _device.createDescriptorAllocator({
        .pools = pools,
    });

    std::vector<rhi::Shader> stages{
        load::engineShader(
            "shaders/vk_guide", {.device = &_device, .stage = rhi::ShaderStage::VERTEX}),
        load::engineShader(
            "shaders/vk_guide", {.device = &_device, .stage = rhi::ShaderStage::FRAGMENT}),
    };

    _graphicsPipeline = _device.createGraphicsPipeline({
        .rasterizer =
            {
                .config =
                    rhi::TriangleRasterizerConfig{
                        .cullMode = rhi::CullMode::BACK,
                        .polygonMode = rhi::PolygonMode::FILL,
                        .winding = rhi::Winding::CCW,
                    },
            },
        .depthTest = {
            .enableDepthTest = true,
            .writeDepth = true,
            .depthCompareOp = rhi::CompareOp::LESS,
        },
        .colorFormat = _resources.colorHandle->format(),
        .depthStencilFormat = _resources.depthStencilHandle->format(),
        .stages = stages,
        .layouts = {},
        .pushConstants =
            std::vector<rhi::PushConstantDesc>{
                rhi::PushConstantDesc::fromType<TestPushConstants>(rhi::ShaderStage::VERTEX),
            },
    });
}

void TestRenderer::tick() {
    if (_device.window.shouldClose()) {
        okay::Engine.shutdown();
        return;
    }

    _device.window.pollEvents();

    // TEST RENDER
    renderNextFrame();
    _frameIndex = (_frameIndex + 1) % MAX_FLAMES_IN_FLIGHT;
}

void TestRenderer::postTick() {}

void TestRenderer::renderNextFrame() {
    FrameResources& fResources = _frameResources[_frameIndex];
    // wait on fence
    bool success = fResources.fence.waitBlocking();
    if (!success) {
        // Something is wrong
        Engine.logger.error("Failed to acquire frame resource!");
        return;
    }
    fResources.fence.reset();

    // acquire next image
    Option<std::uint32_t> nextImageIdx =
        _device.swapchain.getNextImageIdx(fResources.swapchainSemaphore);
    if (nextImageIdx.isNone()) {
        Engine.logger.error("Failed to acquire next image in the swapchain!");
        return;
    }

    // record command buffer
    rhi::CommandBuffer& cb = fResources.commandBuffer;
    cb.reset();
    cb.begin(_device.getGraphicsQueue());

    // cb.add(rhi::cmd::BindVertexBuffer{.vertexBuffer = *_resources.vertexBuffer});

    cb.add(rhi::cmd::BindIndexBuffer{
        .indexBuffer = *_resources.indexBuffer, .type = rhi::IndexType::UINT32});

    _resources.colorHandle->transition(cb, {.destLayout = rhi::TextureLayout::GENERAL});

    _resources.colorHandle->transition(
        cb, {.destLayout = rhi::TextureLayout::COLOR_ATTACHMENT_OPTIMAL});
    _resources.depthStencilHandle->transition(
        cb, {.destLayout = rhi::TextureLayout::DEPTH_STENCIL_ATTACHMENT_OPTIMAL});

    cb.add(rhi::cmd::BeginRendering{
        .gpDesc = _graphicsPipeline.desc(),
        .color = *_resources.colorHandle,
        .depthStencil = *_resources.depthStencilHandle,
        .clearColorValue = glm::vec4(0.0f),
        .clearDepthStencilValue = rhi::DepthStencilValue {
            .depth = 1.0f,
            .stencil = 0
        },
    });

    _graphicsPipeline.bind(cb);

    cb.add(rhi::cmd::SetViewport{
        .width = static_cast<float>(_device.window.width()),
        .height = static_cast<float>(_device.window.height()),
    });
    cb.add(rhi::cmd::SetClip{
        .width = _device.window.width(),
        .height = _device.window.height(),
    });

    float t = static_cast<float>(Engine.time->timeSinceStartMs()) / 500.0f;
    TestPushConstants pushConstantData{
        .renderMatrix = glm::perspective(glm::radians(90.0f), 1.0f, 0.01f, 10000.0f) *
                        glm::lookAt(
                            glm::vec3(glm::cos(t), 0.5f, glm::sin(t)) * 30.0f,
                            glm::vec3(0.0f),
                            glm::vec3(0.0f, 1.0f, 0.0f)),
        .vertexBufferAddr = _resources.vertexBuffer->getAddr(),
    };

    cb.add(rhi::cmd::PushConstant{
        .data = rhi::PushConstantPayload(pushConstantData, 0),
        .stage = rhi::ShaderStage::VERTEX,
        .layout = _graphicsPipeline.getLayout(),
    });

    cb.add(rhi::cmd::DrawIndexed{
        .indegxCount =
            static_cast<std::uint32_t>(_resources.indexBuffer->size() / sizeof(std::uint32_t)),
        .instanceCount = 1,
        .firstIndex = 0,
        .firstInstance = 0,
    });
    cb.add(rhi::cmd::EndRendering{});

    // blit to swapchain
    rhi::Texture nextImage = _device.swapchain.getImage(nextImageIdx.value());
    cb.add(rhi::cmd::Blit{.src = *_resources.colorHandle, .dest = nextImage});
    nextImage.transition(cb,
        {
            .destLayout = rhi::TextureLayout::GENERAL,
        });
    nextImage.transition(cb, {.destLayout = rhi::TextureLayout::PRESENT_SRC});

    // submit
    rhi::GPUSemaphore renderSemaphore = _presentSemaphores[nextImageIdx.value()];
    cb.end();
    cb.submit(
        // wait on
        {&fResources.swapchainSemaphore, 1},
        // signal
        {&renderSemaphore, 1},
        fResources.fence);

    // present image
    _device.swapchain.present(_device.getGraphicsQueue(), renderSemaphore, nextImageIdx.value());
}

}  // namespace okay
