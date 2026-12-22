// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// command_buffer.hpp - Okay Engine

#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

class CommandBuffer {
   public:
    CommandBuffer() {};
    CommandBuffer(vk::CommandBuffer cmdBuf) : _cmdBuffer(cmdBuf) {}

   private:
    vk::CommandBuffer _cmdBuffer;
};

struct CommandPoolDescription {
    std::uint32_t numBuffers{2};
    std::uint32_t queueFamilyIndex;  // TODO: replace this with something outside of an index (some
                                     // type of handle?)
};

class CommandPool {
   public:
    CommandPool();
    CommandPool(vk::Device device, CommandPoolDescription description);

   private:
    CommandPoolDescription _desc;
    vk::CommandPool _pool;
    std::vector<CommandBuffer> _cmdBuffers;
};

}  // namespace okay::rhi
