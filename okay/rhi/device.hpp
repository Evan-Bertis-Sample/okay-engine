// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// device.hpp - Okay Engine

#pragma once

#include <okay/platform/surface.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/swapchain.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/vma.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/object_pool.hpp>
#include <okay/util/result.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

struct RenderDeviceConfig {
    const char* applicationName{"Okay Application"};
    SurfaceConfig surfaceConfig;
};

using TextureHandle = ObjectPool<Texture>::ObjectPoolHandle;
using BufferHandle = ObjectPool<Buffer>::ObjectPoolHandle;

class RenderDevice {
   public:
    RenderDeviceConfig config;
    Logger logger;

    RenderDevice(const RenderDeviceConfig& config)
        : config(config), _surface(config.surfaceConfig), _swapchain({}) {}

    // lifetime
    Failable initialize();
    void shutdown();

    TextureHandle createTexture(const TextureDescription& desc);
    BufferHandle createBuffer(const BufferDescription& desc);

    TextureFormat getDepthAttachmentFormat() const;

    // TODO: move surface to renderer
    Surface& surface() {
        return _surface;
    }

   private:
    vk::Instance _vkInstance;
    vk::PhysicalDevice _vkPhysicalDevice;
    vk::Device _vkDevice;
    vk::Queue _vkGraphicsQueue;
    vk::SurfaceKHR _vkSurface;
    VmaAllocator _vmaAllocator;

    Swapchain _swapchain;
    Surface _surface;

    bool _init{false};
    ObjectPool<Texture> _texturePool;
    ObjectPool<Buffer> _bufferPool;
};

}  // namespace okay::rhi
