// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_device.hpp - Okay Engine

#pragma once

#include <okay/platform/window.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/descriptor.hpp>
#include <okay/rhi/graphics_pipeline.hpp>
#include <okay/rhi/swapchain.hpp>
#include <okay/rhi/synchronization.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/vma.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/object_pool.hpp>
#include <okay/util/result.hpp>

#include <functional>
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
    Swapchain swapchain;

    // TODO: move window to renderer
    Window window;

    RenderDevice() : window({}) {}
    RenderDevice(const RenderDeviceConfig& config)
        : config(config), window(config.windowConfig), swapchain() {}

    // lifetime
    Failable initialize();
    void shutdown();

    // RHI primitives
    TextureHandle createTexture(const TextureDescription& desc);
    BufferHandle createBuffer(const BufferDescription& desc);
    CommandPool createCommandPool(const CommandPoolDescription& desc);
    GraphicsPipeline createGraphicsPipeline(const GraphicsPipelineDescription& desc);
    Program createProgram(const ProgramDescription& desc);
    DescriptorAllocator createDescriptorAllocator(const DescriptorAllocatorDescription& desc);
    DescriptorLayout createDescriptorLayout(const DescriptorLayoutDescription& desc);

    // TODO: create a higher-level synchronization primitive in the vein of other RHIs
    Fence createFence(const FenceDescription& desc = {});
    GPUSemaphore createSemaphore(const GPUSemaphoreDescription& desc = {});

    // Platform queries
    TextureFormat getDepthAttachmentFormat() const;

    // utilities
    struct ImmediateSubmitContext {
        CommandBuffer cb;
    };

    void immediateSubmit(std::function<void(ImmediateSubmitContext)> fn);

    // TODO: remove this
    vk::Queue getGraphicsQueue() const {
        return _vkGraphicsQueue;
    }

   private:
    vk::Instance _vkInstance;
    vk::PhysicalDevice _vkPhysicalDevice;
    vk::Device _vkDevice;
    vk::Queue _vkGraphicsQueue;
    vk::SurfaceKHR _vkSurface;
    VmaAllocator _vmaAllocator;

    bool _init{false};
    ObjectPool<Texture> _texturePool;
    ObjectPool<Buffer> _bufferPool;

    // immediate submit bookkeeping (probably move this down the line!)
    Fence _imFence;
    CommandPool _imCbPool;
    CommandBuffer _imCb;
};

}  // namespace okay::rhi
