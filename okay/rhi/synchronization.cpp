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

} // namespace okay::rhi
