// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_command_impl.hpp - Okay Engine

#pragma once

#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/commands.hpp>
#include <okay/util/type.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi::vkimpl {

template <typename T>
    requires VariantMember<T, Command>
inline void addToCb(vk::CommandBuffer buffer, const T& command) = delete;

template <>
inline void addToCb(vk::CommandBuffer buffer, const cmd::SetViewport& setVp) {
    vk::Viewport vp{
        .width = setVp.width,
        .height = setVp.height,
        .minDepth = setVp.minDepth,
        .maxDepth = setVp.maxDepth,
    };
    buffer.setViewport(0, 1, &vp);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, const cmd::SetClip& setClip) {
    vk::Rect2D rect{
        .extent{
            .width = setClip.width,
            .height = setClip.height,
        },
    };
    buffer.setScissor(0, 1, &rect);
}

}  // namespace okay::rhi::vkimpl
