#include "swapchain.hpp"

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

bool Swapchain::initialize(vk::SurfaceKHR surface,
    vk::Instance instance,
    vk::PhysicalDevice physicalDevice,
    vk::Device device) {
    vk::SurfaceCapabilitiesKHR surfaceCaps = physicalDevice.getSurfaceCapabilitiesKHR(surface);
    std::vector<vk::SurfaceFormatKHR> supportedFormats =
        physicalDevice.getSurfaceFormatsKHR(surface);
    std::vector<vk::PresentModeKHR> supportedPresentModes =
        physicalDevice.getSurfacePresentModesKHR(surface);

    Option<vk::SurfaceFormatKHR> format = _config.imageFormat.select(supportedFormats);
    if (format.isNone()) {
        // log
        return false;
    }

    Option<vk::PresentModeKHR> present = _config.presentMode.select(supportedPresentModes);
    if (present.isNone()) {
        // log
        return false;
    }

    Option<vk::SurfaceTransformFlagBitsKHR> transformFlags =
        _config.preTransform.selectFromVkFlags(surfaceCaps.supportedTransforms);
    if (transformFlags.isNone()) {
        // log
        return false;
    }

    vk::SwapchainCreateInfoKHR swapchainCreateInfo{
        .surface = surface,
        .minImageCount = surfaceCaps.minImageCount,
        .imageFormat = format.value().format,
        .imageColorSpace = format.value().colorSpace,
        .imageExtent = surfaceCaps.currentExtent,
        .imageArrayLayers = 1,
        .imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
        .preTransform = transformFlags.value(),
        .compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
        .presentMode = present.value(),
    };

    _swapchain = device.createSwapchainKHR(swapchainCreateInfo);

    return true;
}

void Swapchain::shutdown(vk::Device device) {
    device.destroySwapchainKHR(_swapchain);
}

}  // namespace okay::rhi
