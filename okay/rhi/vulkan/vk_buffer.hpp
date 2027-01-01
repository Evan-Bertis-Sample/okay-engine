// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_buffer.hpp - Okay Engine

#pragma once

#include <okay/rhi/vma.hpp>
#include <okay/util/logger.hpp>
#include <okay/util/result.hpp>

#include <glm/glm.hpp>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

enum class BufferUsage : std::uint32_t {
    TRANSFER_SRC = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eTransferSrc),
    TRANSFER_DEST = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eTransferDst),
    UNIFORM_TEXEL = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eUniformTexelBuffer),
    STORAGE_TEXEL = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eStorageTexelBuffer),
    UNIFORM = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eUniformBuffer),
    STORAGE = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eStorageBuffer),
    INDEX = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eIndexBuffer),
    VERTEX = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eVertexBuffer),
    INDIRECT = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eIndirectBuffer),
    DEVICE_ADDRESS = static_cast<std::uint32_t>(vk::BufferUsageFlagBits::eShaderDeviceAddress)
};

constexpr BufferUsage operator|(BufferUsage lhs, BufferUsage rhs) noexcept {
    return static_cast<BufferUsage>(static_cast<std::underlying_type<BufferUsage>::type>(lhs) |
                                    static_cast<std::underlying_type<BufferUsage>::type>(rhs));
}

enum class BufferMemoryAccess : std::uint8_t { GPU_ONLY, CPU_UPLOAD, CPU_READBACK };

struct BufferDescription {
    std::size_t size{0};
    BufferUsage usage{BufferUsage::TRANSFER_DEST};
    BufferMemoryAccess memoryAccess{BufferMemoryAccess::GPU_ONLY};
};

// mildly strict type-safe wrapper instead of passing a u64 everywhere
enum class BufferAddress : std::uint64_t {};

class Buffer {
   public:
    Buffer() {}
    Buffer(vk::Device device, VmaAllocator allocator, BufferDescription description);

    BufferAddress getAddr() const;

    vk::Buffer toVk() const {
        return _vkBuffer;
    }

    template <typename T>
    bool setData(std::span<T> data, std::uint32_t offset = 0) {
        return setData(data.data(), data.size_bytes(), offset);
    }

    bool setData(const void* data, std::uint32_t size, std::uint32_t offset);

    template <typename T>
    bool write(const T& structure, std::uint32_t offset) {
        return setData(structure, sizeof(T), offset);
    }

    std::uint32_t size() const {
        return _desc.size;
    }

   private:
    BufferDescription _desc;
    vk::Device _vkDevice;
    vk::Buffer _vkBuffer;
    VmaAllocation _vmaAllocation;
    VmaAllocationInfo _vmaAllocInfo;
};

};  // namespace okay::rhi
