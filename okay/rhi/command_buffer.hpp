// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// command_buffer.hpp - Okay Engine

#pragma once

#include <okay/rhi/commands.hpp>
#include <okay/rhi/synchronization.hpp>
#include <okay/util/option.hpp>

#include <cstdint>
#include <variant>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

// clang-format off
using Command =
    std::variant<
        cmd::SetViewport,
        cmd::SetClip,
        cmd::ClearColor
    >;
//clang-format on

class CommandBuffer {
   public:
    CommandBuffer() {};
    CommandBuffer(vk::CommandBuffer cmdBuf) : _vkCmdBuffer(cmdBuf) {}

    void begin(vk::Queue queue);
    void add(const Command &command);
    void end();
    void submit(std::span<GPUSemaphore> waitOn, std::span<GPUSemaphore> signalComplete, Fence fence);
    void reset();

    vk::CommandBuffer toVk() const { return _vkCmdBuffer; }

   private:
    vk::CommandBuffer _vkCmdBuffer;
    vk::Queue _vkQueue;
};

struct CommandPoolDescription {
    std::uint32_t numBuffers{2};
    std::uint32_t queueFamilyIndex;  // TODO: replace this with something outside of an index (some
                                     // type of handle?)
};

class CommandPool {
   public:
    CommandPool() {}
    CommandPool(vk::Device device, CommandPoolDescription description);

    CommandBuffer& getBuffer(std::uint32_t idx);

   private:
    CommandPoolDescription _desc;
    vk::CommandPool _vkCmdPool;
    std::vector<CommandBuffer> _cmdBuffers;
};

}  // namespace okay::rhi
