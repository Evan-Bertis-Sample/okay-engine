// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_convert.hpp - Okay Engine

#pragma once

#include <okay/rhi/buffer.hpp>
#include <okay/rhi/descriptor.hpp>
#include <okay/rhi/graphics_pipeline.hpp>
#include <okay/rhi/program.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/types.hpp>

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

    static inline vk::CullModeFlags toVkCullMode(CullMode mode) {
        return static_cast<vk::CullModeFlagBits>(mode);
    }

    static inline vk::PolygonMode toVkPolygonMode(PolygonMode mode) {
        return static_cast<vk::PolygonMode>(mode);
    }

    static inline vk::FrontFace toVkFrontFace(Winding winding) {
        return static_cast<vk::FrontFace>(winding);
    }

    static inline vk::CompareOp toVkCompareOp(CompareOp op) {
        return static_cast<vk::CompareOp>(op);
    }

    static inline vk::BlendFactor toVkBlendFactor(BlendFactor factor) {
        return static_cast<vk::BlendFactor>(factor);
    }

    static inline vk::BlendOp toVkBlendOp(BlendOp op) {
        return static_cast<vk::BlendOp>(op);
    }

    static inline vk::ColorComponentFlags toVkColorComponentMask(ColorComponentMask mask) {
        vk::ColorComponentFlags flags{};

        if (mask.r)
            flags |= vk::ColorComponentFlagBits::eR;
        if (mask.g)
            flags |= vk::ColorComponentFlagBits::eG;
        if (mask.b)
            flags |= vk::ColorComponentFlagBits::eB;
        if (mask.a)
            flags |= vk::ColorComponentFlagBits::eA;

        return flags;
    }

    static inline vk::SampleCountFlagBits toVkSampleCount(MultiSampleCount count) {
        return static_cast<vk::SampleCountFlagBits>(count);
    }

    static inline vk::LogicOp toVkLogicOp(LogicOp op) {
        return static_cast<vk::LogicOp>(op);
    }

    static inline vk::ShaderStageFlagBits toVkShaderStage(ShaderStage stage) {
        return static_cast<vk::ShaderStageFlagBits>(stage);
    }

    static inline vk::BufferUsageFlags toVkBufferSuage(BufferUsage usage) {
        return static_cast<vk::BufferUsageFlags>(static_cast<std::uint32_t>(usage));
    }

    static inline vk::IndexType toVkIndexType(IndexType type) {
        return static_cast<vk::IndexType>(type);
    }

    static inline vk::DescriptorType toVkDescriptorType(DescriptorType type) {
        return static_cast<vk::DescriptorType>(type);
    }
};

}  // namespace okay::rhi
