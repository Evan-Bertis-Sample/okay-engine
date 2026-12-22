// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// device.hpp - Okay Engine

#pragma once

#include <okay/platform/window.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/swapchain.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/synchronization.hpp>
#include <okay/rhi/vma.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/object_pool.hpp>
#include <okay/util/result.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

struct RenderDeviceConfig {
    const char* applicationName{"Okay Application"};
    WindowConfig windowConfig;
};

using TextureHandle = ObjectPool<Texture>::ObjectPoolHandle;
using BufferHandle = ObjectPool<Buffer>::ObjectPoolHandle;

class RenderDevice {
   public:
    RenderDeviceConfig config;
    Logger logger;

    RenderDevice(const RenderDeviceConfig& config)
        : config(config), _window(config.windowConfig), _swapchain({}) {}

    // lifetime
    Failable initialize();
    void shutdown();

    // RHI primitives
    TextureHandle createTexture(const TextureDescription& desc);
    BufferHandle createBuffer(const BufferDescription& desc);
    CommandPool createCommandPool(const CommandPoolDescription &desc);
    Fence createFence(const FenceDescription &desc = {});

    // Platform queries
    TextureFormat getDepthAttachmentFormat() const;

    // TODO: move window to renderer
    Window& window() {
        return _window;
    }

   private:
    vk::Instance _vkInstance;
    vk::PhysicalDevice _vkPhysicalDevice;
    vk::Device _vkDevice;
    vk::Queue _vkGraphicsQueue;
    vk::SurfaceKHR _vkSurface;
    VmaAllocator _vmaAllocator;

    Swapchain _swapchain;
    Window _window;

    bool _init{false};
    ObjectPool<Texture> _texturePool;
    ObjectPool<Buffer> _bufferPool;
};

}  // namespace okay::rhi
