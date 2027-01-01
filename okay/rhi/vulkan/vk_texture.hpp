// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_texture.hpp - Okay Engine

#pragma once

#include "vulkan/vulkan.hpp"

#include <okay/rhi/vma.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/option.hpp>
#include <okay/util/result.hpp>

#include <glm/glm.hpp>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>

namespace okay::rhi {

class CommandBuffer;

enum class TextureFormat : std::uint32_t {
    // srgb (nonlinear)
    RGBA8 = static_cast<uint32_t>(vk::Format::eR8G8B8A8Srgb),
    RGBA16 = static_cast<uint32_t>(vk::Format::eR16G16B16A16Sfloat),

    // unorm [0.0, 1.0]
    RGBA8_UNORM = static_cast<uint32_t>(vk::Format::eR8G8B8A8Unorm),
    RGBA16_UNORM = static_cast<uint32_t>(vk::Format::eR16G16B16A16Unorm),

    // snorm [-1.0, 1.0]
    RGBA8_SNORM = static_cast<uint32_t>(vk::Format::eR8G8B8A8Snorm),
    RGBA16_SNORM = static_cast<uint32_t>(vk::Format::eR16G16B16A16Snorm),

    // depth
    D32_SFLOAT_S8_UINT = static_cast<uint32_t>(vk::Format::eD32SfloatS8Uint),
    D24_UNORM_S8_UINT = static_cast<uint32_t>(vk::Format::eD24UnormS8Uint)
};

enum TextureType : std::uint8_t {
    TYPE_1D = static_cast<std::uint8_t>(vk::ImageType::e1D),
    TYPE_2D = static_cast<std::uint8_t>(vk::ImageType::e2D),
    TYPE_3D = static_cast<std::uint8_t>(vk::ImageType::e3D)
};

enum class TextureUsage : std::uint32_t {
    TRANSFER_SRC = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eTransferSrc),
    TRANSFER_DEST = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eTransferDst),
    SAMPLED = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eSampled),
    STORAGE = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eStorage),
    COLOR_ATTACHMENT = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eColorAttachment),
    DEPTH_STENCIL = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eDepthStencilAttachment),
    TRANSIENT_ATTACHMENT = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eTransientAttachment),
    INPUT_ATTACHMENT = static_cast<std::uint32_t>(vk::ImageUsageFlagBits::eInputAttachment)
};

enum class TextureLayout : std::uint32_t {
    UNDEFINED = static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_UNDEFINED),
    GENERAL = static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_GENERAL),
    COLOR_ATTACHMENT_OPTIMAL = static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL),
    DEPTH_STENCIL_ATTACHMENT_OPTIMAL =
        static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL),
    DEPTH_STENCIL_READ_ONLY_OPTIMAL =
        static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL),
    SHADER_READ_ONLY_OPTIMAL = static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL),
    TRANSFER_SRC_OPTIMAL = static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL),
    TRANSFER_DST_OPTIMAL = static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL),
    PRESENT_SRC = static_cast<std::uint32_t>(VK_IMAGE_LAYOUT_PRESENT_SRC_KHR)
};

// TODO: remove vulkan types from enum declaration to use proper conversion functions between shared

struct TextureDescription {
    TextureFormat format{TextureFormat::RGBA8};
    TextureType type{TextureType::TYPE_2D};
    union {
        struct {
            std::uint32_t width;
            std::uint32_t height;
            std::uint32_t depth{1};
        };
        glm::vec<3, std::uint32_t> extent;
    };
    TextureUsage usage{TextureUsage::TRANSFER_DEST};
    std::uint32_t mipLevels{1};
};

struct TextureTransitionDescription {
    Option<TextureFormat> destFormat{};
    Option<TextureLayout> destLayout{};
};

class Texture {
   public:
    Texture() {}
    Texture(vk::Device device, VmaAllocator allocator, TextureDescription description);
    Texture(vk::Device device, vk::Image image, TextureDescription description);

    void transition(CommandBuffer& cb, TextureTransitionDescription transition);
    glm::vec<3, std::uint32_t> extent() const {
        return _desc.extent;
    }

    TextureLayout layout() const {
        return _layout;
    }

    TextureFormat format() const {
        return _desc.format;
    }

    // TODO: remove
    vk::Image toVk() const {
        return _vkImage;
    }

    vk::ImageView vkView() const {
        return (_vkImageViews.size() > 0) ? _vkImageViews[0] : VK_NULL_HANDLE;
    }

   private:
    static vk::ImageAspectFlags getAspectMask(TextureFormat format);

    TextureDescription _desc;
    vk::Image _vkImage;
    std::vector<vk::ImageView> _vkImageViews;
    VmaAllocation _vmaAllocation;
    TextureLayout _layout{TextureLayout::UNDEFINED};
};

}  // namespace okay::rhi
