// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// command_buffer.hpp - Okay Engine

#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>
#include <okay/util/option.hpp>


namespace okay::rhi {

class CommandBuffer {
   public:
    struct Recorder {
        Recorder(CommandBuffer &buf) :
            _cmdBuf(buf) {}

        private:
        CommandBuffer &_cmdBuf;

    };

    CommandBuffer() {};
    CommandBuffer(vk::CommandBuffer cmdBuf) : _vkCmdBuffer(cmdBuf) {}

    Recorder begin() { return Recorder(*this); };
    void submit(Recorder &recorder);

   private:
    vk::CommandBuffer _vkCmdBuffer;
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
