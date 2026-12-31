// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// types.hpp - Okay Engine

#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

enum class IndexType : std::uint8_t {
    UINT16 = static_cast<std::uint8_t>(vk::IndexType::eUint16),
    UINT32 = static_cast<std::uint8_t>(vk::IndexType::eUint32),
};

struct DepthStencilValue {
    float depth;
    std::uint32_t stencil;
};

}  // namespace okay::rhi
