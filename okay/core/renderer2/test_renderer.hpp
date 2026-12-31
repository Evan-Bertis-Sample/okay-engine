// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// test_renderer.hpp - Okay Engine

#pragma once

// Test renderer for the development of renderer v2
// directly accesses RHI for now

#include <okay/core/engine/system.hpp>
#include <okay/platform/window.hpp>
#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/descriptor.hpp>
#include <okay/rhi/device.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/graphics_pipeline.hpp>
#include <okay/rhi/synchronization.hpp>

namespace okay {

struct TestRendererSettings {
    WindowConfig windowConfig;
};

struct TestPushConstants {
    glm::mat4 renderMatrix;
    rhi::BufferAddress vertexBufferAddr;
};

class TestRenderer : public System<SystemScope::ENGINE> {
   public:
    TestRenderer(TestRendererSettings settings)
        : _settings(settings),
          _device(rhi::RenderDeviceConfig{
              .applicationName = settings.windowConfig.title,
              .windowConfig = settings.windowConfig,
          }) {}

    void initialize() override;
    void tick() override;
    void postTick() override;

   private:
    static constexpr std::uint32_t MAX_FLAMES_IN_FLIGHT{2};

    TestRendererSettings _settings;
    rhi::RenderDevice _device;
    rhi::GraphicsPipeline _graphicsPipeline;
    rhi::DescriptorAllocator _descriptorAllocator;

    struct RenderResources {
        rhi::TextureHandle colorHandle;
        rhi::TextureHandle depthStencilHandle;
        rhi::BufferHandle vertexBuffer;
        rhi::BufferHandle indexBuffer;
        rhi::CommandPool commandPool;
    };

    struct FrameResources {
        rhi::CommandBuffer commandBuffer;
        rhi::Fence fence;
        rhi::GPUSemaphore swapchainSemaphore;
    };

    RenderResources _resources;
    std::array<FrameResources, MAX_FLAMES_IN_FLIGHT> _frameResources;
    // TODO: make this sync internal to swapchain
    std::vector<rhi::GPUSemaphore> _presentSemaphores;
    std::uint32_t _frameIndex{0};

    void renderNextFrame();
};

}  // namespace okay
