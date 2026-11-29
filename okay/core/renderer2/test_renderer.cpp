#include "test_renderer.hpp"

#include <okay/core/engine/engine.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/texture.hpp>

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
        .width = _surface.width(),
        .height = _surface.height(),
        .usage = rhi::TextureUsage::DEPTH_STENCIL,
    });

    _resources.vertexBuffer = _device.createBuffer({
        .size = 100,
        .usage = rhi::BufferUsage::VERTEX | rhi::BufferUsage::TRANSFER_DEST,
        .memoryAccess = rhi::BufferMemoryAccess::GPU_ONLY,
    });
}
void TestRenderer::tick() {}

}  // namespace okay
