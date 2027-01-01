// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_swapchain.hpp - Okay Engine

#pragma once

#include <okay/platform/platform_option.hpp>
#include <okay/platform/window.hpp>
#include <okay/rhi/synchronization.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/object_pool.hpp>
#include <okay/util/result.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

struct SwapchainConfig {
    PlatformOption<vk::SurfaceFormatKHR> imageFormat{
        PlatformOptions::onlyAccept((vk::SurfaceFormatKHR){
            .format = vk::Format::eR8G8B8A8Srgb, .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear})};

    PlatformOption<vk::SurfaceTransformFlagBitsKHR> preTransform{
        PlatformOptions::onlyAccept(vk::SurfaceTransformFlagBitsKHR::eIdentity)};

    PlatformOption<vk::CompositeAlphaFlagBitsKHR> compositeAlpha{
        PlatformOptions::onlyAccept(vk::CompositeAlphaFlagBitsKHR::eOpaque)};

    PlatformOption<vk::PresentModeKHR> presentMode{
        PlatformOptions::onlyAccept(vk::PresentModeKHR::eFifo)};
};

class Swapchain {
   public:
    Swapchain() {}
    Swapchain(vk::Device device, SwapchainConfig config) : _vkDevice(device), _config(config) {}

    Failable initialize(
        const Window& window, vk::SurfaceKHR surface, vk::PhysicalDevice physicalDevice);
    void shutdown(vk::Device device);

    Option<std::uint32_t> getNextImageIdx(
        GPUSemaphore semaphore, std::uint64_t timeout = SyncTimeouts::MAX);
    Texture getImage(std::uint32_t idx);
    std::size_t numImages() const;

    void present(vk::Queue queue, GPUSemaphore waitOn, std::uint32_t imagesIndex);

   private:
    SwapchainConfig _config;

    vk::Device _vkDevice;
    vk::SwapchainKHR _vkSwapchain;
    TextureDescription _swapchainImageTextureDesc;
};

}  // namespace okay::rhi
