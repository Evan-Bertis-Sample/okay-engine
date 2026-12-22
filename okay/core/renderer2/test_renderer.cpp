#include "test_renderer.hpp"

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
        .width = _device.window().width(),
        .height = _device.window().height(),
        .usage = rhi::TextureUsage::DEPTH_STENCIL,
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
}

void TestRenderer::tick() {
    if (_device.window().shouldClose()) {
        okay::Engine.shutdown();
        return;
    }

    _device.window().pollEvents();
}

void TestRenderer::postTick() {
}

}  // namespace okay
