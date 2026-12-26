#include "test_renderer.hpp"

#include "okay/core/asset/generic/program_loader.hpp"
#include "okay/rhi/commands.hpp"

#include <okay/core/asset/asset_util.hpp>
#include <okay/core/engine/engine.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/texture.hpp>

#include <GLFW/glfw3.h>
#include <span>

namespace okay {

void TestRenderer::initialize() {
    Failable deviceInit = _device.initialize();

    if (deviceInit.isError()) {
        Engine.logger.error("Failed to initialize renderer! {}", deviceInit.error());
        Engine.shutdown();
        return;
    }

    _resources.depthHandle = _device.createTexture({
        .format = _device.getDepthAttachmentFormat(),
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
    _resources.vertexBuffer = _device.createBuffer({
        .size =
            data.vertices.size() * sizeof(MeshVertex) + data.indices.size() * sizeof(std::uint32_t),
        .usage =
            rhi::BufferUsage::VERTEX | rhi::BufferUsage::INDEX | rhi::BufferUsage::TRANSFER_DEST,
        .memoryAccess = rhi::BufferMemoryAccess::CPU_UPLOAD,
    });

    // vertices
    _resources.vertexBuffer->setData(std::span(data.vertices), 0);
    // indices
    _resources.vertexBuffer->setData(std::span(data.indices), data.vertices.size());

    // per frame resources
    for (std::size_t frameIdx = 0; frameIdx < _frameResources.size(); frameIdx++) {
        _frameResources[frameIdx] = {
            .commandBuffer = _resources.commandPool.getBuffer(frameIdx),
            .fence = _device.createFence(),
            .imageAcquiredSemaphore = _device.createSemaphore(),
            .renderCompleteSemaphore = _device.createSemaphore(),
        };
    }

    std::vector<rhi::Shader> stages{
        load::engineShader(
            "shaders/vk_guide", {.device = &_device, .stage = rhi::ShaderStage::VERTEX}),
        load::engineShader(
            "shaders/vk_guide", {.device = &_device, .stage = rhi::ShaderStage::FRAGMENT}),
    };

    _graphicsPipeline = _device.createGraphicsPipeline({.stages = stages});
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
    Engine.logger.debug("waiting on fence!");
    bool success = fResources.fence.waitBlocking();
    if (!success) {
        // Something is wrong
        Engine.logger.error("Failed to acquire frame resource!");
        return;
    }
    fResources.fence.reset();
    Engine.logger.debug("acquired frame!");

    // acquire next image
    Option<std::uint32_t> nextImageIdx =
        _device.swapchain.getNextImageIdx(fResources.imageAcquiredSemaphore);
    if (nextImageIdx.isNone()) {
        Engine.logger.error("Failed to acquire next image in the swapchain!");
        return;
    }
    Engine.logger.debug("acquired next image!");

    // record command buffer
    rhi::CommandBuffer& cb = fResources.commandBuffer;
    cb.reset();
    cb.begin(_device.getGraphicsQueue());

    _resources.colorHandle->transition(cb, {.destLayout = rhi::TextureLayout::GENERAL});

    rhi::Texture nextImage = _device.swapchain.getImage(nextImageIdx.value());
    nextImage.transition(cb,
        {
            .destLayout = rhi::TextureLayout::GENERAL,
        });

    cb.add(rhi::cmd::SetViewport{
        .width = static_cast<float>(_device.window.width()),
        .height = static_cast<float>(_device.window.height()),
    });
    cb.add(rhi::cmd::SetClip{
        .width = _device.window.width(),
        .height = _device.window.height(),
    });
    cb.add(rhi::cmd::ClearColor{
        .texture = *_resources.colorHandle,
        .color = glm::vec4(glm::sin(static_cast<float>(Engine.time->timeSinceStartMs()) / 500.0f)),
    });

    cb.add(rhi::cmd::Blit{.src = *_resources.colorHandle, .dest = nextImage});

    nextImage.transition(cb, {.destLayout = rhi::TextureLayout::PRESENT_SRC});
    // submit
    cb.end();
    cb.submit(
        // wait on
        {&fResources.imageAcquiredSemaphore, 1},
        // signal
        {&fResources.renderCompleteSemaphore, 1},
        fResources.fence);

    // present image
    _device.swapchain.present(
        _device.getGraphicsQueue(), fResources.renderCompleteSemaphore, nextImageIdx.value());

    Engine.logger.debug("rendered frame!");
}

}  // namespace okay
