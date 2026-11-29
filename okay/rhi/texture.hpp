// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// texture.hpp - Okay Engine

#pragma once

#include <okay/rhi/vma.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/result.hpp>

#include <glm/glm.hpp>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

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

enum TextureType : std::uint8_t { TYPE_1D, TYPE_2D, TYPE_3D };

enum class TextureUsage : std::uint32_t {
    TRANSFER_SRC,
    TRANSFER_DEST,
    SAMPLED,
    STORAGE,
    COLOR_ATTACHMENT,
    DEPTH_STENCIL,
    TRANSIENT_ATTACHMENT,
    INPUT_ATTACHMENT
};

inline TextureUsage operator|(TextureUsage lhs, TextureUsage rhs) {
    return static_cast<TextureUsage>(static_cast<std::underlying_type<TextureUsage>::type>(lhs) |
                                     static_cast<std::underlying_type<TextureUsage>::type>(rhs));
}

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
    TextureUsage usage{TextureUsage::TRANSFER_DEST | TextureUsage::SAMPLED};
    std::uint32_t mipLevels{0};
};

class Texture {
   public:
    Texture() {}
    Texture(vk::Device device, VmaAllocator allocator, TextureDescription description);

   private:
    static vk::ImageAspectFlags getAspectMask(TextureFormat format);

    TextureDescription _desc;
    vk::Image _image;
    std::vector<vk::ImageView> _imageViews;
};

}  // namespace okay::rhi
