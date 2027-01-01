// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_synchronization.hpp - Okay Engine

#pragma once

#include <limits>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

struct SyncTimeouts {
    static constexpr std::uint64_t MAX = std::numeric_limits<std::uint64_t>::max();
    static constexpr std::uint64_t AGGRESSIVE_NS = 1e8;
};

struct FenceDescription {
    bool initSignaled{true};
};

struct Fence {
    Fence() {}
    Fence(vk::Device device, FenceDescription description);

    bool waitBlocking(std::uint64_t timeoutNs = SyncTimeouts::MAX);
    void reset();

    // TODO: remove vk
    vk::Fence toVk() const {
        return _vkFence;
    }

   private:
    vk::Fence _vkFence;
    vk::Device _vkDevice;
    FenceDescription _desc;
};

// TODO: Remove semaphores from rhi

struct GPUSemaphoreDescription {};

struct GPUSemaphore {
    GPUSemaphore() {}
    GPUSemaphore(vk::Device device, GPUSemaphoreDescription description);

    // TODO: remove
    vk::Semaphore toVk() const {
        return _vkSemaphore;
    }

   private:
    vk::Semaphore _vkSemaphore;
    vk::Device _vkDevice;
    GPUSemaphoreDescription _desc;
};

}  // namespace okay::rhi
