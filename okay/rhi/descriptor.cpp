#include "descriptor.hpp"

#include <algorithm>
#include <vulkan/vulkan.hpp>
#include <okay/rhi/vulkan/vk_convert.hpp>

namespace okay::rhi {

DescriptorAllocator::DescriptorAllocator(vk::Device device, DescriptorAllocatorDescription desc) : _device(device) {
    std::vector<vk::DescriptorPoolSize> poolSizes;
    poolSizes.reserve(desc.pools.size());
    std::transform(
        desc.pools.begin(),
        desc.pools.end(),
        std::back_inserter(poolSizes),
        [](DescriptorAllocatorDescription::PoolDescription p) -> vk::DescriptorPoolSize {
            return vk::DescriptorPoolSize {
                .type = Convert::toVkDescriptorType(p.type),
                .descriptorCount = p.poolSize
            };
        }
    );

    vk::DescriptorPoolCreateInfo dpCreateInfo {
        .flags = static_cast<vk::DescriptorPoolCreateFlags>(0),
        .poolSizeCount = static_cast<std::uint32_t>(poolSizes.size()),
        .pPoolSizes = poolSizes.data(),
    };

    vk::Result res = device.createDescriptorPool(&dpCreateInfo, nullptr, &_vkDescriptorPool);

    if (res != vk::Result::eSuccess) {
        throw std::runtime_error("Failed to create descriptor pool!");
    }
}

DescriptorSet DescriptorAllocator::allocate(DescriptorLayout layout) {
    vk::DescriptorSetLayout vkLayout = layout.toVk();
    vk::DescriptorSetAllocateInfo dsAllocInfo{
        .descriptorPool = _vkDescriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts = &vkLayout,
    };

    vk::DescriptorSet set;
    auto res = _device.allocateDescriptorSets(&dsAllocInfo, &set);

    if (res != vk::Result::eSuccess) {
        throw std::runtime_error("Failed to allocate a descriptor set!");
    }

    return DescriptorSet(set);
}

} // namespace okay::rhi
