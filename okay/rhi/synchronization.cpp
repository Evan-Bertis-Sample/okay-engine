#include "synchronization.hpp"

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

Fence::Fence(vk::Device device, FenceDescription description) {
    vk::FenceCreateFlags flags{0};
    if (description.initSignaled) {
        flags |= vk::FenceCreateFlagBits::eSignaled;
    }

    vk::FenceCreateInfo fenceCreateInfo {
        .flags = flags,
    };

    _vkFence = device.createFence(fenceCreateInfo);
}

bool Fence::waitBlocking(vk::Device device, std::uint64_t timeoutNs) {
    vk::Result result = device.waitForFences(
        _vkFence,
        vk::True,
        timeoutNs
    );

    if (result == vk::Result::eTimeout) {
        return false;
    }

    return true;
}

void Fence::reset(vk::Device device) {
    device.resetFences(_vkFence);
}

} // namespace okay::rhi
