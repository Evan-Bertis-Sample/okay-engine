// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_command_impl.hpp - Okay Engine

#pragma once

#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/commands.hpp>
#include <okay/rhi/graphics_pipeline.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/vulkan/vk_convert.hpp>
#include <okay/util/type.hpp>

#include <span>
#include <vulkan/vulkan.hpp>

namespace okay::rhi::vkimpl {

// utilities

inline void transitionTexture(vk::CommandBuffer buffer, Texture& texture, TextureLayout layout) {
    if (texture.layout() == layout) {
        return;
    }

    if (layout == TextureLayout::UNDEFINED) {
        return;
    }

    CommandBuffer rhiCB{buffer};
    texture.transition(rhiCB, {.destLayout = layout});
}

inline bool ensureTextureIsInLayout(vk::CommandBuffer buffer,
    Texture& texture,
    std::span<const TextureLayout> acceptableLayouts,
    TextureLayout fallback,
    TextureLayout& outPrev) {
    outPrev = texture.layout();

    if (std::ranges::find(acceptableLayouts, outPrev) != acceptableLayouts.end()) {
        return false;
    }

    transitionTexture(buffer, texture, fallback);
    return true;
}

inline void restoreTextureLayout(
    vk::CommandBuffer buffer, Texture& texture, TextureLayout previousLayout) {
    transitionTexture(buffer, texture, previousLayout);
}

// command implementations

template <typename T>
    requires VariantMember<T, Command>
inline void addToCb(vk::CommandBuffer buffer, T command) = delete;

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::SetViewport setVp) {
    vk::Viewport vp{
        .y = setVp.height,
        .width = setVp.width,
        .height = -setVp.height,
        .minDepth = setVp.minDepth,
        .maxDepth = setVp.maxDepth,
    };
    buffer.setViewport(0, 1, &vp);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::SetClip setClip) {
    vk::Rect2D rect{
        .extent{
            .width = setClip.width,
            .height = setClip.height,
        },
    };
    buffer.setScissor(0, 1, &rect);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::ClearColor clear) {
    constexpr std::array acceptableLayouts{
        TextureLayout::TRANSFER_DST_OPTIMAL,
        TextureLayout::GENERAL,
    };

    TextureLayout initialLayout;
    bool transitioned = ensureTextureIsInLayout(buffer,
        clear.texture,
        acceptableLayouts,
        TextureLayout::TRANSFER_DST_OPTIMAL,
        initialLayout);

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

    buffer.clearColorImage(clear.texture.toVk(),
        Convert::toVkLayout(clear.texture.layout()),
        clearColor,
        subresourceRange);

    if (transitioned) {
        restoreTextureLayout(buffer, clear.texture, initialLayout);
    }
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::Blit blit) {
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

    constexpr std::array acceptableSrcLayouts{
        TextureLayout::TRANSFER_SRC_OPTIMAL,
        TextureLayout::GENERAL,
    };

    constexpr std::array acceptableDestLayouts{
        TextureLayout::TRANSFER_DST_OPTIMAL,
        TextureLayout::GENERAL,
    };

    TextureLayout initialSrcLayout;
    TextureLayout initialDestLayout;

    bool srcTransitioned = ensureTextureIsInLayout(buffer,
        blit.src,
        acceptableSrcLayouts,
        TextureLayout::TRANSFER_SRC_OPTIMAL,
        initialSrcLayout);

    bool destTransitioned = ensureTextureIsInLayout(buffer,
        blit.dest,
        acceptableDestLayouts,
        TextureLayout::TRANSFER_DST_OPTIMAL,
        initialDestLayout);

    vk::BlitImageInfo2 blitInfo{
        .srcImage = blit.src.toVk(),
        .srcImageLayout = Convert::toVkLayout(blit.src.layout()),
        .dstImage = blit.dest.toVk(),
        .dstImageLayout = Convert::toVkLayout(blit.dest.layout()),
        .regionCount = 1,
        .pRegions = &imageBlit,
        // TODO: make this an RHI type
        .filter = vk::Filter::eLinear,
    };

    buffer.blitImage2(blitInfo);

    if (srcTransitioned) {
        restoreTextureLayout(buffer, blit.src, initialSrcLayout);
    }

    if (destTransitioned) {
        restoreTextureLayout(buffer, blit.dest, initialDestLayout);
    }
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::DrawIndexed d) {
    buffer.drawIndexed(d.indexCount, d.instanceCount, d.firstIndex, 0, d.firstInstance);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::BeginRendering br) {
    vk::Rect2D rect{
        .offset = {0, 0},
        .extent = {br.color.extent().x, br.color.extent().y},
    };

    auto texToAttachment = [](Texture texture, bool supported) -> vk::RenderingAttachmentInfo {
        return {
            .imageView = supported ? texture.vkView() : VK_NULL_HANDLE,
            .imageLayout = Convert::toVkLayout(texture.layout()),
            .resolveMode = vk::ResolveModeFlagBits::eNone,
        };
    };

    vk::RenderingAttachmentInfo colorAttachment = texToAttachment(br.color, true);
    vk::RenderingAttachmentInfo depthAttachment =
        texToAttachment(br.depthStencil, br.gpDesc.depthTest.enableDepthTest);
    vk::RenderingAttachmentInfo stencilAttachment =
        texToAttachment(br.depthStencil, br.gpDesc.stencilTest.enableStencilTest);

    if (br.clearColorValue.isSome()) {
        colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
        std::array<float, 4> channels = {
            br.clearColorValue->r,
            br.clearColorValue->g,
            br.clearColorValue->b,
            br.clearColorValue->a,
        };
        colorAttachment.clearValue.color = vk::ClearColorValue{channels};
    }

    if (br.clearDepthStencilValue.isSome()) {
        depthAttachment.loadOp = vk::AttachmentLoadOp::eClear;
        stencilAttachment.loadOp = vk::AttachmentLoadOp::eClear;

        vk::ClearDepthStencilValue dsClearVal = vk::ClearDepthStencilValue{
            br.clearDepthStencilValue->depth, br.clearDepthStencilValue->stencil};
        depthAttachment.clearValue.depthStencil = dsClearVal;
        stencilAttachment.clearValue.depthStencil = dsClearVal;
    }

    vk::RenderingInfo renderInfo{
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
inline void addToCb(vk::CommandBuffer buffer, cmd::EndRendering er) {
    buffer.endRendering();
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::CopyBuffer copy) {
    vk::BufferCopy bCopy{
        .srcOffset = copy.srcOffset,
        .dstOffset = copy.destOffset,
        .size = static_cast<vk::DeviceSize>(copy.size.isSome() ? *copy.size : copy.src.size()),
    };

    buffer.copyBuffer(copy.src.toVk(), copy.dest.toVk(), 1, &bCopy);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::BindVertexBuffer bind) {
    vk::Buffer vert = bind.vertexBuffer.toVk();
    vk::DeviceSize offsets[] = {0};
    buffer.bindVertexBuffers(0, 1, &vert, offsets);
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::BindIndexBuffer bind) {
    buffer.bindIndexBuffer(
        bind.indexBuffer.toVk(), vk::DeviceSize{0}, Convert::toVkIndexType(bind.type));
}

template <>
inline void addToCb(vk::CommandBuffer buffer, cmd::PushConstant push) {
    buffer.pushConstants(push.layout.toVk(),
        Convert::toVkShaderStage(push.stage),
        push.data.offset,
        push.data.size,
        push.data.blob.data());
};

}  // namespace okay::rhi::vkimpl
