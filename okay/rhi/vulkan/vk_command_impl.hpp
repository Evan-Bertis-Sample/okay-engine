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

template <>
inline void addToCb(vk::CommandBuffer buffer, const cmd::ClearColor &clear) {
    vk::ClearColorValue clearColor;
    clearColor.setFloat32(
        std::array<float, 4>{
            clear.color.r,
            clear.color.g,
            clear.color.b,
            clear.color.a,
        }
    );
    vk::ImageSubresourceRange subresourceRange {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0,
        .levelCount = vk::RemainingMipLevels,
        .baseArrayLayer = 0,
        .layerCount = vk::RemainingArrayLayers,
    };
    buffer.clearColorImage(clear.texture.toVk(), vk::ImageLayout::eGeneral, clearColor, subresourceRange);
}

}  // namespace okay::rhi::vkimpl
