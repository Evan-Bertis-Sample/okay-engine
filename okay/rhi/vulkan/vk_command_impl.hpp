// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_command_impl.hpp - Okay Engine

#pragma once

#include "vulkan/vulkan.hpp"
#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/commands.hpp>
#include <okay/rhi/vulkan/vk_convert.hpp>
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
inline void addToCb(vk::CommandBuffer buffer, const cmd::ClearColor& clear) {
    vk::ClearColorValue clearColor;
    clearColor.setFloat32(std::array<float, 4>{
        clear.color.r,
        clear.color.g,
        clear.color.b,
        clear.color.a,
    });
    vk::ImageSubresourceRange subresourceRange{
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0,
        .levelCount = vk::RemainingMipLevels,
        .baseArrayLayer = 0,
        .layerCount = vk::RemainingArrayLayers,
    };
    buffer.clearColorImage(
        clear.texture.toVk(), vk::ImageLayout::eGeneral, clearColor, subresourceRange);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, const cmd::Blit& blit) {
    glm::vec<3, std::int32_t> srcBottomRight =
        blit.srcSize.isSome()
            ? blit.srcOffset + static_cast<glm::vec<3, std::int32_t>>(blit.srcSize.value())
            : blit.srcOffset + static_cast<glm::vec<3, std::int32_t>>(blit.src.extent());

    glm::vec<3, std::int32_t> destBottomRight =
        blit.destSize.isSome()
            ? blit.destOffset + static_cast<glm::vec<3, std::int32_t>>(blit.destSize.value())
            : blit.destOffset + static_cast<glm::vec<3, std::int32_t>>(blit.dest.extent());

    vk::ImageBlit2 imageBlit{
        .srcSubresource =
            {
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .mipLevel = 0,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        .srcOffsets =
            std::array<vk::Offset3D, 2>{
                Convert::toVkOffset(blit.srcOffset),
                Convert::toVkOffset(srcBottomRight),
            },
        .dstSubresource =
            {
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .mipLevel = 0,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        .dstOffsets =
            std::array<vk::Offset3D, 2>{
                Convert::toVkOffset(blit.destOffset),
                Convert::toVkOffset(destBottomRight),
            },
    };

    vk::BlitImageInfo2 blitInfo{
        .srcImage = blit.src.toVk(),
        .srcImageLayout = Convert::toVkLayout(blit.src.layout()),
        .dstImage = blit.dest.toVk(),
        .dstImageLayout = Convert::toVkLayout(blit.dest.layout()),
        // TODO: make this an RHI type
        .regionCount = 1,
        .pRegions = &imageBlit,
        .filter = vk::Filter::eLinear,
    };

    buffer.blitImage2(blitInfo);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, const cmd::Draw &d) {
    buffer.draw(
        d.vertexCount,
        d.instanceCount,
        d.firstVertex,
        d.firstInstance
    );
}

template <>
inline void addToCb(vk::CommandBuffer buffer, const cmd::BeginRendering &br) {
    vk::Rect2D rect {
        .offset = {0, 0},
        .extent = {br.color.extent().x, br.color.extent().y},
    };

    auto texToAttachment = [](Texture texture) -> vk::RenderingAttachmentInfo {
        return {
            .imageView = texture.vkView(),
            .imageLayout = Convert::toVkLayout(texture.layout()),
            .resolveMode = vk::ResolveModeFlagBits::eNone,
        };
    };

    vk::RenderingAttachmentInfo colorAttachment = texToAttachment(br.color);
    vk::RenderingAttachmentInfo depthAttachment = texToAttachment(br.depth);
    vk::RenderingAttachmentInfo stencilAttachment = texToAttachment(br.stencil);

    vk::RenderingInfo renderInfo {
        .renderArea = rect,
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachment,
        .pDepthAttachment = &depthAttachment,
        .pStencilAttachment = &stencilAttachment,
    };

    buffer.beginRendering(renderInfo);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, const cmd::EndRendering &er) {
    buffer.endRendering();
}

}  // namespace okay::rhi::vkimpl
