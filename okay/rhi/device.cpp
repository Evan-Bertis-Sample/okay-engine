#include "device.hpp"

#include "Include/vulkan/vulkan_hpp_macros.hpp"
#include "vulkan/vulkan.hpp"

#include <okay/platform/surface.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/vma.hpp>
#include <okay/util/result.hpp>

#include "Include/vulkan/vulkan_core.h"
#include <array>
#include <vulkan/vulkan.hpp>

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE

namespace okay::rhi {

static std::vector<const char*> VK_LAYERS = {"VK_LAYER_KHRONOS_validation"};

static std::vector<const char*> VK_DEVICE_EXTENSIONS = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};

Failable RenderDevice::initialize() {
    if (_init) {
        return Failable::errorResult("Render device already initialized!");
    }

    // Instance initialization

    VULKAN_HPP_DEFAULT_DISPATCHER.init();
    vk::ApplicationInfo appInfo{
        .pApplicationName = config.applicationName,
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "okay_engine_vk",
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = vk::ApiVersion12,
    };

    _surface.initialize();
    std::vector<const char*> requiredExtensions = _surface.requiredVulkanExtensions();

    vk::InstanceCreateInfo instanceCreateInfo{
        .pApplicationInfo = &appInfo,
        .enabledLayerCount = static_cast<std::uint32_t>(VK_LAYERS.size()),
        .ppEnabledLayerNames = VK_LAYERS.data(),
        .enabledExtensionCount = static_cast<std::uint32_t>(requiredExtensions.size()),
        .ppEnabledExtensionNames = requiredExtensions.data(),
    };

    _vkInstance = vk::createInstance(instanceCreateInfo);
    VULKAN_HPP_DEFAULT_DISPATCHER.init(_vkInstance);

    std::vector<vk::PhysicalDevice> physicalDevices = _vkInstance.enumeratePhysicalDevices();
    if (physicalDevices.empty()) {
        return Failable::errorResult("No physical devices!");
    }

    // Device initialization

    _vkPhysicalDevice = physicalDevices[0];

    _vkSurface = _surface.createVulkanSurface(_vkInstance);
    vk::SurfaceCapabilitiesKHR surfaceCaps =
        _vkPhysicalDevice.getSurfaceCapabilitiesKHR(_vkSurface);

    std::vector<vk::QueueFamilyProperties> qFamilyProps =
        _vkPhysicalDevice.getQueueFamilyProperties();
    bool hasGraphicsQueue = false;
    uint32_t queueFamilyIndex = 0;
    for (std::uint32_t i = 0; i < qFamilyProps.size(); ++i) {
        if ((qFamilyProps[i].queueFlags & vk::QueueFlagBits::eGraphics) &&
            _vkPhysicalDevice.getSurfaceSupportKHR(i, _vkSurface)) {
            queueFamilyIndex = i;
            hasGraphicsQueue = true;
            break;
        }
    }

    if (!hasGraphicsQueue) {
        return Failable::errorResult("No graphics queue supported!");
    }

    float queuePriority = 1.0f;
    vk::DeviceQueueCreateInfo queueCreateInfo{
        .queueFamilyIndex = queueFamilyIndex,
        .queueCount = 1,
        .pQueuePriorities = &queuePriority,
    };
    vk::DeviceCreateInfo deviceCreateInfo{
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queueCreateInfo,
        .enabledExtensionCount = static_cast<std::uint32_t>(VK_DEVICE_EXTENSIONS.size()),
        .ppEnabledExtensionNames = VK_DEVICE_EXTENSIONS.data(),
    };

    _vkDevice = _vkPhysicalDevice.createDevice(deviceCreateInfo);
    VULKAN_HPP_DEFAULT_DISPATCHER.init(_vkDevice);

    _vkGraphicsQueue = _vkDevice.getQueue(queueFamilyIndex, 0);

    // VMA Setup
    const auto& dispatcher = VULKAN_HPP_DEFAULT_DISPATCHER;
    VmaVulkanFunctions vkFunctions{
        .vkGetInstanceProcAddr = dispatcher.vkGetInstanceProcAddr,
        .vkGetDeviceProcAddr = dispatcher.vkGetDeviceProcAddr,
        .vkCreateImage = dispatcher.vkCreateImage,
    };

    VmaAllocatorCreateInfo allocatorCI{
        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        .physicalDevice = *reinterpret_cast<VkPhysicalDevice*>(&_vkPhysicalDevice),
        .device = *reinterpret_cast<VkDevice*>(&_vkDevice),
        .pVulkanFunctions = &vkFunctions,
        .instance = *reinterpret_cast<VkInstance*>(&_vkInstance),
    };

    VkResult vmaResult = vmaCreateAllocator(&allocatorCI, &_vmaAllocator);
    if (vmaResult != VK_SUCCESS) {
        return Failable::errorResult("Failed to initialize VMA!");
    }

    // Swapchain initialization

    bool swapchainCreated =
        _swapchain.initialize(_vkSurface, _vkInstance, _vkPhysicalDevice, _vkDevice);
    if (!swapchainCreated) {
        return Failable::errorResult("Failed to create swapchain!");
    }

    // setup depth buffer

    TextureHandle depthHandle = createTexture({.format = getDepthAttachmentFormat(),
        .type = TextureType::TYPE_2D,
        // TODO : remove coupling of render resolution to surface resolution
        .width = _surface.width(),
        .height = _surface.height(),
        .usage = TextureUsage::DEPTH_STENCIL});

    _init = true;

    return Failable::ok();
}

TextureFormat RenderDevice::getDepthAttachmentFormat() const {
    return TextureFormat::D32_SFLOAT_S8_UINT;
}

void RenderDevice::shutdown() {
    if (!_init)
        return;

    _vkDevice.waitIdle();

    _swapchain.shutdown(_vkDevice);
    _vkDevice.destroy();

    _vkInstance.destroySurfaceKHR(_vkSurface);
    _vkInstance.destroy();

    _surface.destroy();
}

TextureHandle createTexture(const TextureDescription& desc) {
    if (desc.width == 0 || desc.height == 0 || desc.height == 0) {
        return TextureHandle::invalidHandle();
    }

    vk::ImageCreateInfo imageCreateInfo{
        .imageType = static_cast<vk::ImageType>(desc.type),
        .format = static_cast<vk::Format>(desc.format),
        .extent = {.width = desc.width, .height = desc.height, .depth = desc.depth},
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
        .initialLayout = vk::ImageLayout::eUndefined,
    };
}

}  // namespace okay::rhi
