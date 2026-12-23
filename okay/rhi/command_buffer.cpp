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
    _vkCmdPool = device.createCommandPool(commandPoolCreateInfo);

    vk::CommandBufferAllocateInfo cbCreateInfo {
      .commandPool = _vkCmdPool,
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

CommandBuffer& CommandPool::getBuffer(std::uint32_t idx) {
    if (idx < _cmdBuffers.size()) {
        return _cmdBuffers.at(idx);
    }

    throw std::runtime_error("CommandPool::getBuffer: tried to grab a buffer that doesn't exist!");
}

void CommandBuffer::submit(CommandBuffer::Recorder &recorder) {
}

} // namespace okay::rhi
