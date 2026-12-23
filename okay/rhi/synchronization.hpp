// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// synchronization.hpp - Okay Engine

#pragma once

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

struct FenceDescription {
  bool initSignaled{false};
};

struct Fence {
    Fence() {}
    Fence(vk::Device device, FenceDescription description);

    bool waitBlocking(std::uint64_t timeoutNs = 3.2e7);
    void reset();

    private:
    vk::Fence _vkFence;
    vk::Device _vkDevice;
    FenceDescription _desc;
};




} // namespace okay::rhi
