#include "texture.hpp"

#include "vulkan/vulkan.hpp"

#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/vma.hpp>
#include <okay/rhi/vulkan/vk_convert.hpp>

#include <format>
#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

Texture::Texture(vk::Device device, VmaAllocator allocator, TextureDescription desc) : _desc(desc) {
    vk::ImageCreateInfo imageCreateInfo{
        .imageType = Convert::toVkType(desc.type),
        .format = Convert::toVkFormat(desc.format),
        .extent = {.width = desc.width, .height = desc.height, .depth = desc.depth},
        .mipLevels = desc.mipLevels,
        .arrayLayers = 1,
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = vk::ImageTiling::eOptimal,
        // TODO: make usage able to represent multiple capabilities to avoid doing this
        .usage = Convert::toVkUsage(desc.usage) | vk::ImageUsageFlagBits::eTransferDst |
                 vk::ImageUsageFlagBits::eTransferSrc,
        .initialLayout = vk::ImageLayout::eUndefined,
    };

    VmaAllocationCreateInfo allocCreateInfo{
        .usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
    };

    VkResult createImageResult = vmaCreateImage(allocator,
        reinterpret_cast<VkImageCreateInfo*>(&imageCreateInfo),
        &allocCreateInfo,
        reinterpret_cast<VkImage*>(&_vkImage),
        &_vmaAllocation,
        nullptr);

    if (createImageResult != VK_SUCCESS) {
        throw std::runtime_error(
            std::format("vmaCreateImage error: {}", string_VkResult(createImageResult)));
    }

    for (std::uint32_t i = 0; i < desc.mipLevels; i++) {
        vk::ImageViewCreateInfo viewCreateInfo{
            .image = _vkImage,
            .viewType = Convert::toVkViewType(desc.type),
            .format = Convert::toVkFormat(desc.format),
            .subresourceRange{
                .aspectMask = Texture::getAspectMask(desc.format),
                .baseMipLevel = i,
                .levelCount = 1,
                .layerCount = 1,
            },
        };

        vk::ImageView view = device.createImageView(viewCreateInfo);
        _vkImageViews.push_back(view);
    }
}

Texture::Texture(vk::Device device, vk::Image image, TextureDescription description)
    : _vkImage(image), _desc(description) {
    vk::ImageViewCreateInfo viewCreateInfo{
        .image = _vkImage,
        .viewType = Convert::toVkViewType(_desc.type),
        .format = Convert::toVkFormat(_desc.format),
        .subresourceRange{
            .aspectMask = Texture::getAspectMask(_desc.format),
            .levelCount = 1,
            .layerCount = 1,
        },
    };

    vk::ImageView view = device.createImageView(viewCreateInfo);
    _vkImageViews.push_back(view);
}

void Texture::transition(CommandBuffer& cb, TextureTransitionDescription transition) {
    TextureFormat destFormat =
        transition.destFormat.isSome() ? *transition.destFormat : _desc.format;
    TextureLayout destLayout = transition.destLayout.isSome() ? *transition.destLayout : _layout;

    vk::ImageMemoryBarrier2 imageBarrier{
        // TODO: give a way to specify a mask (this is okay with low transitions per frame, but
        // suboptimal)
        .srcStageMask = vk::PipelineStageFlagBits2::eAllCommands,
        .srcAccessMask = static_cast<vk::AccessFlags2>(0),
        .dstStageMask = vk::PipelineStageFlagBits2::eAllCommands,
        // Also probably suboptimal
        .dstAccessMask = vk::AccessFlagBits2::eMemoryWrite | vk::AccessFlagBits2::eMemoryRead,
        .oldLayout = Convert::toVkLayout(_layout),
        .newLayout = Convert::toVkLayout(destLayout),
        .image = _vkImage,
        .subresourceRange{
            .aspectMask = Texture::getAspectMask(destFormat),
            .levelCount = 1,
            .layerCount = 1,
        },
    };

    vk::DependencyInfo barrierDependency{
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &imageBarrier,
    };

    cb.toVk().pipelineBarrier2(barrierDependency);
    _layout = destLayout;
}

vk::ImageAspectFlags Texture::getAspectMask(TextureFormat format) {
    switch (format) {
        case TextureFormat::RGBA8:
        case TextureFormat::RGBA16:
        case TextureFormat::RGBA8_UNORM:
        case TextureFormat::RGBA16_UNORM:
        case TextureFormat::RGBA8_SNORM:
        case TextureFormat::RGBA16_SNORM:
            return vk::ImageAspectFlagBits::eColor;
        case TextureFormat::D32_SFLOAT_S8_UINT:
        case TextureFormat::D24_UNORM_S8_UINT:
            return vk::ImageAspectFlagBits::eDepth | vk::ImageAspectFlagBits::eStencil;
    }
}

}  // namespace okay::rhi
