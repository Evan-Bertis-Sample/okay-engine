#include "descriptor.hpp"

#include <okay/rhi/vulkan/vk_convert.hpp>

#include <algorithm>
#include <numeric>
#include <ranges>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

DescriptorLayout::DescriptorLayout(vk::Device device, DescriptorLayoutDescription desc) {
    std::vector<vk::DescriptorSetLayoutBinding> vkBindings;
    vkBindings.reserve(desc.bindings.size());
    std::transform(desc.bindings.begin(),
        desc.bindings.end(),
        std::back_inserter(vkBindings),
        [desc](const DescriptorLayoutDescription::Binding& bind) -> vk::DescriptorSetLayoutBinding {
            return vk::DescriptorSetLayoutBinding{
                .binding = bind.binding,
                .descriptorType = Convert::toVkDescriptorType(bind.type),
                .descriptorCount = 1,
                .stageFlags = Convert::toVkShaderStage(desc.stage),
            };
        });

    vk::DescriptorSetLayoutCreateInfo dsCreateInfo{
        // TODO: expose the relevant flags to description
        .flags = static_cast<vk::DescriptorSetLayoutCreateFlags>(0),
        .bindingCount = static_cast<std::uint32_t>(vkBindings.size()),
        .pBindings = vkBindings.data(),
    };

    auto res = device.createDescriptorSetLayout(&dsCreateInfo, nullptr, &_vkLayout);

    if (res != vk::Result::eSuccess) {
        throw std::runtime_error("Failed to create descriptor layout!");
    }
}

DescriptorAllocator::DescriptorAllocator(vk::Device device, DescriptorAllocatorDescription desc)
    : _device(device) {
    std::vector<vk::DescriptorPoolSize> poolSizes;
    poolSizes.reserve(desc.pools.size());
    std::uint32_t maxSets = 0;
    std::transform(desc.pools.begin(),
        desc.pools.end(),
        std::back_inserter(poolSizes),
        [&maxSets](DescriptorAllocatorDescription::PoolDescription p) -> vk::DescriptorPoolSize {
            // ugly but easy
            maxSets += p.poolSize;
            return vk::DescriptorPoolSize{
                .type = Convert::toVkDescriptorType(p.type),
                .descriptorCount = p.poolSize,
            };
        });

    vk::DescriptorPoolCreateInfo dpCreateInfo{
        .flags = static_cast<vk::DescriptorPoolCreateFlags>(0),
        .maxSets = maxSets,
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

}  // namespace okay::rhi
