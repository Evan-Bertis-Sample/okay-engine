// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// descriptor.hpp - Okay Engine

#pragma once

#include <okay/rhi/graphics_pipeline.hpp>

#include <cstdint>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

enum class DescriptorType : std::uint8_t {
    SAMPLER = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_SAMPLER),
    COMBINED_IMAGE_SAMPLER = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER),
    SAMPLED_IMAGE = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE),
    STORAGE_IMAGE = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE),
    UNIFORM_TEXEL_BUFFER = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER),
    STORAGE_TEXEL_BUFFER = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER),
    UNIFORM_BUFFER = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER),
    STORAGE_BUFFER = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER),
    UNIFORM_BUFFER_DYNAMIC = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC),
    STORAGE_BUFFER_DYNAMIC = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC),
    INPUT_ATTACHMENT = static_cast<std::uint8_t>(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT),
};

struct DescriptorAllocatorDescription {
    struct PoolDescription {
        DescriptorType type{DescriptorType::SAMPLER};
        std::uint32_t poolSize{1};
    };
    std::span<PoolDescription> pools;
};

struct DescriptorLayoutDescription {
    struct Binding {
        DescriptorType type;
        std::uint32_t binding;
    };

    std::span<Binding> bindings;
    ShaderStage stage;
};

class DescriptorLayout {
   public:
    DescriptorLayout(vk::Device, DescriptorLayoutDescription desc);

    vk::DescriptorSetLayout toVk() const {
        return _vkLayout;
    }

   private:
    vk::DescriptorSetLayout _vkLayout;
};

class DescriptorSet {
   public:
    DescriptorSet() {}
    DescriptorSet(vk::DescriptorSet vkDSet) : _vkDescriptorSet(vkDSet) {}

    vk::DescriptorSet toVK() const {
        return _vkDescriptorSet;
    }

   private:
    vk::DescriptorSet _vkDescriptorSet;
};

class DescriptorAllocator {
   public:
    DescriptorAllocator() {}
    DescriptorAllocator(vk::Device device, DescriptorAllocatorDescription desc);

    DescriptorSet allocate(DescriptorLayout layout);

   private:
    vk::Device _device;
    vk::DescriptorPool _vkDescriptorPool;
};

}  // namespace okay::rhi
