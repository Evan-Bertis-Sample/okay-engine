#include "synchronization.hpp"

#include "vulkan/vulkan.hpp"

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

Fence::Fence(vk::Device device, FenceDescription description)
    : _vkDevice(device), _desc(description) {
    vk::FenceCreateFlags flags{0};
    if (description.initSignaled) {
        flags |= vk::FenceCreateFlagBits::eSignaled;
    }

    vk::FenceCreateInfo fenceCreateInfo{
        .flags = flags,
    };

    _vkFence = device.createFence(fenceCreateInfo);
}

bool Fence::waitBlocking(std::uint64_t timeoutNs) {
    vk::Result result = _vkDevice.waitForFences(_vkFence, vk::True, timeoutNs);

    if (result == vk::Result::eTimeout) {
        return false;
    }

    return true;
}

void Fence::reset() {
    _vkDevice.resetFences(_vkFence);
}

GPUSemaphore::GPUSemaphore(vk::Device device, GPUSemaphoreDescription description)
    : _vkDevice(device), _desc(description) {
    vk::SemaphoreCreateInfo semaphoreCreateInfo{};
    _vkSemaphore = device.createSemaphore(semaphoreCreateInfo);
}

}  // namespace okay::rhi
