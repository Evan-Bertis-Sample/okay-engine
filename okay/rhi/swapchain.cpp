#include "swapchain.hpp"

#include <vulkan/vulkan.hpp>
#include <vulkan/vk_enum_string_helper.h>

namespace okay::rhi {

Failable Swapchain::initialize(vk::SurfaceKHR surface,
    vk::Instance instance,
    vk::PhysicalDevice physicalDevice,
    vk::Device device) {
    vk::SurfaceCapabilitiesKHR surfaceCaps = physicalDevice.getSurfaceCapabilitiesKHR(surface);
    std::vector<vk::SurfaceFormatKHR> supportedFormats =
        physicalDevice.getSurfaceFormatsKHR(surface);
    std::vector<vk::PresentModeKHR> supportedPresentModes =
        physicalDevice.getSurfacePresentModesKHR(surface);

    for (auto fmt : supportedFormats) {
        std::cout << string_VkFormat((VkFormat)fmt.format) << " : " << string_VkColorSpaceKHR((VkColorSpaceKHR)fmt.colorSpace) << "\n";
    }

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

    return Failable::ok();
}

void Swapchain::shutdown(vk::Device device) {
    device.destroySwapchainKHR(_swapchain);
}

}  // namespace okay::rhi
