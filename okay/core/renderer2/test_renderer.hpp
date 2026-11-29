// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// test_renderer.hpp - Okay Engine

#pragma once

// Test renderer for the development of renderer v2
// directly accesses RHI for now

#include <okay/core/engine/system.hpp>
#include <okay/platform/surface.hpp>
#include <okay/rhi/device.hpp>

namespace okay {

struct TestRendererSettings {
    SurfaceConfig surfaceConfig;
};

class TestRenderer : public System<SystemScope::ENGINE> {
   public:
    TestRenderer(TestRendererSettings settings)
        : _settings(settings),
          _surface(settings.surfaceConfig),
          _device(rhi::RenderDeviceConfig{
              .applicationName = settings.surfaceConfig.title,
          }) {}

    void initialize() override;
    void tick() override;

   private:
    TestRendererSettings _settings;
    Surface _surface;
    rhi::RenderDevice _device;

    struct RenderResources {
        rhi::TextureHandle depthHandle;
        rhi::BufferHandle vertexBuffer;
    };

    RenderResources _resources;
};

}  // namespace okay
