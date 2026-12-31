#include "device.hpp"

#include <okay/platform/window.hpp>
#include <okay/rhi/buffer.hpp>
#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/graphics_pipeline.hpp>
#include <okay/rhi/swapchain.hpp>
#include <okay/rhi/synchronization.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/vma.hpp>
#include <okay/util/result.hpp>

#include <functional>
#include <vulkan/vulkan.hpp>

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE

namespace okay::rhi {

static std::vector<const char*> VK_LAYERS = {"VK_LAYER_KHRONOS_validation"};

static std::vector<const char*> VK_DEVICE_EXTENSIONS = {VK_KHR_SWAPCHAIN_EXTENSION_NAME,
    VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME,
    VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME};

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
        .apiVersion = vk::ApiVersion13,
    };

    window.initialize();
    std::vector<const char*> requiredExtensions = window.requiredVulkanExtensions();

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

    _vkSurface = window.createVulkanSurface(_vkInstance);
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

    // TODO: check that this device actually supports these features
    vk::PhysicalDeviceExtendedDynamicState3FeaturesEXT eds3Features{};
    vk::PhysicalDeviceVulkan12Features vk12Features{.bufferDeviceAddress = true};
    vk::PhysicalDeviceVulkan13Features vk13Features{
        .synchronization2 = true, .dynamicRendering = true};
    vk::StructureChain<vk::DeviceCreateInfo,
        vk::PhysicalDeviceExtendedDynamicState3FeaturesEXT,
        vk::PhysicalDeviceVulkan12Features,
        vk::PhysicalDeviceVulkan13Features>
        deviceChain{
            deviceCreateInfo,
            eds3Features,
            vk12Features,
            vk13Features,
        };
    _vkDevice = _vkPhysicalDevice.createDevice(deviceChain.get<vk::DeviceCreateInfo>());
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
    swapchain = Swapchain(_vkDevice, {});
    Failable swapchainInitialized = swapchain.initialize(window, _vkSurface, _vkPhysicalDevice);
    if (!swapchainInitialized) {
        return Failable::errorResult("Failed to initialize swapchain!", swapchainInitialized);
    }

    _imCbPool = createCommandPool({
        .numBuffers = 1,
        .queueFamilyIndex = queueFamilyIndex,
    });
    _imCb = _imCbPool.getBuffer(0);
    _imFence = createFence();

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

    swapchain.shutdown(_vkDevice);
    _vkDevice.destroy();

    _vkInstance.destroySurfaceKHR(_vkSurface);
    _vkInstance.destroy();

    window.destroy();
}

TextureHandle RenderDevice::createTexture(const TextureDescription& desc) {
    if (desc.width == 0 || desc.height == 0 || desc.depth == 0) {
        logger.error("Failed to create texture! Invalid size ({}, {}, {})!",
            desc.width,
            desc.height,
            desc.depth);
        return TextureHandle::invalidHandle();
    }

    try {
        Texture texture(_vkDevice, _vmaAllocator, desc);
        return _texturePool.emplace(texture);
    } catch (const std::runtime_error& e) {
        logger.error("Failed to create texture! Error creating handle: {}", e.what());
        return TextureHandle::invalidHandle();
    }

    return TextureHandle::invalidHandle();
}

BufferHandle RenderDevice::createBuffer(const BufferDescription& desc) {
    if (desc.size == 0) {
        return BufferHandle::invalidHandle();
    }

    try {
        Buffer buffer(_vkDevice, _vmaAllocator, desc);
        return _bufferPool.emplace(buffer);
    } catch (std::runtime_error& e) {
        return BufferHandle::invalidHandle();
    }

    return BufferHandle::invalidHandle();
}

CommandPool RenderDevice::createCommandPool(const CommandPoolDescription& desc) {
    return CommandPool(_vkDevice, desc);
}

Fence RenderDevice::createFence(const FenceDescription& desc) {
    return Fence(_vkDevice, desc);
}

GPUSemaphore RenderDevice::createSemaphore(const GPUSemaphoreDescription& desc) {
    return GPUSemaphore(_vkDevice, desc);
}

GraphicsPipeline RenderDevice::createGraphicsPipeline(const GraphicsPipelineDescription& desc) {
    return GraphicsPipeline(_vkDevice, desc);
}

Program RenderDevice::createProgram(const ProgramDescription& desc) {
    return Program(_vkDevice, desc);
}

DescriptorAllocator RenderDevice::createDescriptorAllocator(
    const DescriptorAllocatorDescription& desc) {
    return DescriptorAllocator(_vkDevice, desc);
}

DescriptorLayout RenderDevice::createDescriptorLayout(const DescriptorLayoutDescription& desc) {
    return DescriptorLayout(_vkDevice, desc);
}

void RenderDevice::immediateSubmit(std::function<void(RenderDevice::ImmediateSubmitContext)> fn) {
    _imFence.reset();
    _imCb.reset();
    _imCb.begin(_vkGraphicsQueue);
    ImmediateSubmitContext context{.cb = _imCb};
    fn(context);
    _imCb.end();
    _imCb.submit({}, {}, _imFence);
}

}  // namespace okay::rhi
