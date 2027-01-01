// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_descriptor.hpp - Okay Engine

#pragma once

#include <okay/rhi/descriptor.hpp>
#include <okay/rhi/program.hpp>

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

template <typename T>
struct CanBePushConstantType : std::conditional_t<sizeof(std::remove_cvref_t<T>) < 128 &&
                                                      std::is_trivially_constructible_v<T>,
                                   std::true_type,
                                   std::false_type> {};

template <typename T>
concept CanBePushConstant = CanBePushConstantType<T>::value;

struct PushConstantDesc {
    std::uint32_t size{0};
    std::uint32_t offset{0};
    ShaderStage stage{ShaderStage::VERTEX};

    template <typename T>
        requires CanBePushConstant<T>
    static PushConstantDesc fromType(ShaderStage stage, std::uint32_t offset = 0) {
        return PushConstantDesc{.size = sizeof(T), .offset = offset, .stage = stage};
    }
};

struct PushConstantPayload {
    // guaranteed minimum according to Vulkan spec
    static constexpr std::size_t MAX_PUSH_CONSTANT_SIZE = 128;
    std::array<std::uint8_t, MAX_PUSH_CONSTANT_SIZE> blob;
    std::uint32_t offset;
    std::uint32_t size;

    template <typename T>
        requires CanBePushConstant<T>
    PushConstantPayload(T value, std::uint32_t offset) : offset(offset), size(sizeof(T)) {
        std::memcpy(blob.data(), &value, sizeof(T));
    }
};

}  // namespace okay::rhi
