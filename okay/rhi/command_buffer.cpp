#include "command_buffer.hpp"

#include <vulkan/vulkan.hpp>
#include <vector>
#include <algorithm>

namespace okay::rhi {

CommandPool::CommandPool(vk::Device device, CommandPoolDescription description) :
    _desc(description) {
    vk::CommandPoolCreateInfo commandPoolCreateInfo {
        .queueFamilyIndex = description.queueFamilyIndex,
    };
    _pool = device.createCommandPool(commandPoolCreateInfo);

    vk::CommandBufferAllocateInfo cbCreateInfo {
      .commandPool = _pool,
      .commandBufferCount = description.numBuffers
    };
    std::vector<vk::CommandBuffer> cmdBuffers = device.allocateCommandBuffers(cbCreateInfo);

    std::transform(
        cmdBuffers.begin(),
        cmdBuffers.end(),
        std::back_inserter(_cmdBuffers),
        [](vk::CommandBuffer buffer) -> CommandBuffer {
           return CommandBuffer(buffer);
        });
}

} // namespace okay::rhi
