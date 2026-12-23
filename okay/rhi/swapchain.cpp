#include "swapchain.hpp"

#include "okay/rhi/synchronization.hpp"
#include "okay/rhi/texture.hpp"
#include "vulkan/vulkan.hpp"

#include <limits>
#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

Failable Swapchain::initialize(
    const Window& window, vk::SurfaceKHR surface, vk::PhysicalDevice physicalDevice) {
    if (!_vkDevice) [[unlikely]] {
        return Failable::errorResult("Swapchain was not given a vk::Device at construction!");
    }

    vk::SurfaceCapabilitiesKHR surfaceCaps = physicalDevice.getSurfaceCapabilitiesKHR(surface);
    std::vector<vk::SurfaceFormatKHR> supportedFormats =
        physicalDevice.getSurfaceFormatsKHR(surface);
    std::vector<vk::PresentModeKHR> supportedPresentModes =
        physicalDevice.getSurfacePresentModesKHR(surface);

    Option<vk::SurfaceFormatKHR> format = _config.imageFormat.select(supportedFormats);
    if (format.isNone()) {
        return Failable::errorResult("Unable to select a supported format!");
    }

    Option<vk::PresentModeKHR> present = _config.presentMode.select(supportedPresentModes);
    if (present.isNone()) {
        // log
        return Failable::errorResult("Unable to select a supported present mode!");
    }

    Option<vk::SurfaceTransformFlagBitsKHR> transformFlags =
        _config.preTransform.selectFromVkFlags(surfaceCaps.supportedTransforms);
    if (transformFlags.isNone()) {
        // log
        return Failable::errorResult("Unable to select a supported preTransform!");
    }

    vk::Extent2D swapchainExtent = surfaceCaps.currentExtent;
    // special handling on wayland
    if (swapchainExtent.height == std::numeric_limits<uint32_t>::max() ||
        swapchainExtent.width == std::numeric_limits<uint32_t>::max()) {
        swapchainExtent.height = window.height();
        swapchainExtent.width = window.width();
    }

    vk::SwapchainCreateInfoKHR swapchainCreateInfo{
        .surface = surface,
        .minImageCount = surfaceCaps.minImageCount,
        .imageFormat = format.value().format,
        .imageColorSpace = format.value().colorSpace,
        .imageExtent = swapchainExtent,
        .imageArrayLayers = 1,
        .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
        .preTransform = transformFlags.value(),
        .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
        .presentMode = present.value(),
    };

    _swapchainImageTextureDesc =
        (TextureDescription){.format = Convert::toRhiFormat(format.value().format),
            .type = TextureType::TYPE_2D,
            .width = swapchainExtent.width,
            .height = swapchainExtent.height,
            .usage = TextureUsage::COLOR_ATTACHMENT,
            .mipLevels = 0};

    _vkSwapchain = _vkDevice.createSwapchainKHR(swapchainCreateInfo);

    return Failable::ok();
}

void Swapchain::shutdown(vk::Device device) {
    device.destroySwapchainKHR(_vkSwapchain);
}

Texture Swapchain::getNextImage(GPUSemaphore semaphore, std::uint64_t timeout) {
    vk::AcquireNextImageInfoKHR acquireInfo{
        .swapchain = _vkSwapchain,
        .timeout = timeout,
        .semaphore = semaphore.toVk(),
    };

    auto result = _vkDevice.acquireNextImage2KHR(acquireInfo);
    if (!result.has_value()) {
        return Texture();
    }

    std::vector<vk::Image> images = _vkDevice.getSwapchainImagesKHR(_vkSwapchain);
    vk::Image image = images[result.value];

    return Texture(_vkDevice, image, _swapchainImageTextureDesc);
}

}  // namespace okay::rhi
