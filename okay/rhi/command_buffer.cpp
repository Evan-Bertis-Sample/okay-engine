#include "command_buffer.hpp"

#include <okay/rhi/synchronization.hpp>
#include <okay/rhi/vulkan/vk_command_impl.hpp>

#include <algorithm>
#include <iostream>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

CommandPool::CommandPool(vk::Device device, CommandPoolDescription description)
    : _desc(description) {
    vk::CommandPoolCreateInfo commandPoolCreateInfo{
        .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
        .queueFamilyIndex = description.queueFamilyIndex,
    };
    _vkCmdPool = device.createCommandPool(commandPoolCreateInfo);

    vk::CommandBufferAllocateInfo cbCreateInfo{
        .commandPool = _vkCmdPool, .commandBufferCount = description.numBuffers};
    std::vector<vk::CommandBuffer> cmdBuffers = device.allocateCommandBuffers(cbCreateInfo);
    std::transform(cmdBuffers.begin(),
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

void CommandBuffer::begin(vk::Queue queue) {
    _vkQueue = queue;
    vk::CommandBufferBeginInfo cbBeginInfo{
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
    };
    _vkCmdBuffer.begin(cbBeginInfo);
}

void CommandBuffer::end() {
    _vkCmdBuffer.end();
}

void CommandBuffer::submit(
    std::span<GPUSemaphore> waitOn, std::span<GPUSemaphore> signalComplete, Fence fence) {
    std::vector<vk::SemaphoreSubmitInfoKHR> waitInfos;
    waitInfos.reserve(waitOn.size());
    for (const GPUSemaphore& sem : waitOn) {
        waitInfos.push_back(vk::SemaphoreSubmitInfoKHR{
            .semaphore = sem.toVk(),
            .stageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        });
    }

    std::vector<vk::SemaphoreSubmitInfoKHR> signalInfos;
    signalInfos.reserve(signalComplete.size());
    for (const GPUSemaphore& sem : signalComplete) {
        signalInfos.push_back(vk::SemaphoreSubmitInfoKHR{
            .semaphore = sem.toVk(),
            .stageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        });
    }

    vk::CommandBufferSubmitInfo cbSubmitInfo{
        .commandBuffer = _vkCmdBuffer,
    };

    vk::SubmitInfo2KHR submitInfo{
        .waitSemaphoreInfoCount = static_cast<uint32_t>(waitInfos.size()),
        .pWaitSemaphoreInfos = waitInfos.data(),
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &cbSubmitInfo,
        .signalSemaphoreInfoCount = static_cast<uint32_t>(signalInfos.size()),
        .pSignalSemaphoreInfos = signalInfos.data(),
    };

    try {
        vk::Result res = _vkQueue.submit2(1, &submitInfo, fence.toVk());
    } catch (const vk::SystemError& err) {
        vk::Result resultCode = static_cast<vk::Result>(err.code().value());
        std::cerr << "Vulkan Error (" << vk::to_string(resultCode) << "): " << err.what() << '\n';
    }
}

void CommandBuffer::reset() {
    _vkCmdBuffer.reset();
}

void CommandBuffer::add(const Command& command) {
    std::visit(
        [&](const auto& cmd) {
            vkimpl::addToCb(_vkCmdBuffer, cmd);
        },
        command);
};

}  // namespace okay::rhi
