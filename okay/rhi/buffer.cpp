#include "buffer.hpp"

#include <okay/rhi/vma.hpp>
#include <okay/rhi/vulkan/vk_command_impl.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

Buffer::Buffer(vk::Device device, VmaAllocator allocator, BufferDescription desc) : _desc(desc), _vkDevice(device) {
    vk::BufferCreateInfo bufferCI{
        .size = desc.size,
        .usage = Convert::toVkBufferSuage(desc.usage),
        .sharingMode = vk::SharingMode::eExclusive,
    };

    VmaAllocationCreateInfo allocCreateInfo{
        .usage = VMA_MEMORY_USAGE_AUTO,
    };

    switch (desc.memoryAccess) {
        case BufferMemoryAccess::GPU_ONLY:
            allocCreateInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
            break;

        case BufferMemoryAccess::CPU_UPLOAD:
            allocCreateInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                                    VMA_ALLOCATION_CREATE_MAPPED_BIT;
            break;

        case BufferMemoryAccess::CPU_READBACK:
            allocCreateInfo.flags =
                VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
            break;
    }

    vmaCreateBuffer(allocator,
        reinterpret_cast<VkBufferCreateInfo*>(&bufferCI),
        &allocCreateInfo,
        reinterpret_cast<VkBuffer*>(&_vkBuffer),
        &_vmaAllocation,
        &_vmaAllocInfo);
}

BufferAddress Buffer::getAddr() const {
    vk::BufferDeviceAddressInfo bdaInfo {
        .buffer = _vkBuffer
    };
    vk::DeviceAddress addr = _vkDevice.getBufferAddress(bdaInfo);
    return BufferAddress{addr};
}

bool Buffer::setData(const void* data, std::uint32_t size, std::uint32_t offset) {
    if (_desc.memoryAccess == BufferMemoryAccess::GPU_ONLY)
        return false;

    if (!_vmaAllocInfo.pMappedData)
        return false;

    if (offset > _desc.size || size > _desc.size - offset)
        return false;

    std::memcpy(static_cast<std::uint8_t*>(_vmaAllocInfo.pMappedData) + offset, data, size);
    return true;
}

}  // namespace okay::rhi
