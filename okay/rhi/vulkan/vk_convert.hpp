// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_convert.hpp - Okay Engine

#pragma once

#include "vulkan/vulkan.hpp"

#include <okay/rhi/graphics_pipeline.hpp>
#include <okay/rhi/texture.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

struct Convert {
    static inline TextureFormat toRhiFormat(vk::Format format) {
        return static_cast<TextureFormat>(format);
    }

    static inline vk::Format toVkFormat(TextureFormat format) {
        return static_cast<vk::Format>(format);
    }

    static inline vk::ImageViewType toVkViewType(TextureType type) {
        switch (type) {
            case TextureType::TYPE_1D:
                return vk::ImageViewType::e1D;
                break;
            case TextureType::TYPE_2D:
                return vk::ImageViewType::e2D;
                break;
            case TextureType::TYPE_3D:
                return vk::ImageViewType::e3D;
            default:
                // TODO: log this
                return vk::ImageViewType::e2D;
        }
    }

    static inline vk::ImageType toVkType(TextureType type) {
        switch (type) {
            case TextureType::TYPE_1D:
                return vk::ImageType::e1D;
                break;
            case TextureType::TYPE_2D:
                return vk::ImageType::e2D;
                break;
            case TextureType::TYPE_3D:
                return vk::ImageType::e3D;
            default:
                // TODO: log this
                return vk::ImageType::e2D;
        }
    }

    static inline vk::ImageLayout toVkLayout(TextureLayout layout) {
        return static_cast<vk::ImageLayout>(layout);
    }

    static inline vk::ImageUsageFlagBits toVkUsage(TextureUsage usage) {
        return static_cast<vk::ImageUsageFlagBits>(usage);
    }

    static inline vk::PrimitiveTopology toVkPrimitive(DrawPrimitiveKind prim) {
        return static_cast<vk::PrimitiveTopology>(prim);
    }

    static inline vk::Extent3D toVkExtent(glm::vec<3, std::uint32_t> extent) {
        return vk::Extent3D{
            .width = extent.x,
            .height = extent.y,
            .depth = extent.z,
        };
    }

    static inline vk::Offset3D toVkOffset(glm::vec<3, std::int32_t> extent) {
        return vk::Offset3D{
            .x = extent.x,
            .y = extent.y,
            .z = extent.z,
        };
    }
};

}  // namespace okay::rhi
