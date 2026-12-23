#include "texture.hpp"

#include "vulkan/vulkan.hpp"

#include <okay/rhi/vma.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

Texture::Texture(vk::Device device, VmaAllocator allocator, TextureDescription desc) : _desc(desc) {
    vk::ImageCreateInfo imageCreateInfo{
        .imageType = static_cast<vk::ImageType>(desc.type),
        .format = static_cast<vk::Format>(desc.format),
        .extent = {.width = desc.width, .height = desc.height, .depth = desc.depth},
        .mipLevels = desc.mipLevels,
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
        .initialLayout = vk::ImageLayout::eUndefined,
    };

    VmaAllocationCreateInfo allocCreateInfo{
        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO,
    };

    VkResult createImageResult = vmaCreateImage(allocator,
        reinterpret_cast<VkImageCreateInfo*>(&imageCreateInfo),
        &allocCreateInfo,
        reinterpret_cast<VkImage*>(&_vkImage),
        &_vmaAllocation,
        nullptr);

    if (createImageResult != VK_SUCCESS) {
        throw std::runtime_error("Unable to create image!");
    }

    vk::ImageViewType imageViewType = vk::ImageViewType::e2D;
    switch (desc.type) {
        case TextureType::TYPE_1D:
            imageViewType = vk::ImageViewType::e1D;
            break;
        case TextureType::TYPE_2D:
            imageViewType = vk::ImageViewType::e2D;
            break;
        case TextureType::TYPE_3D:
            imageViewType = vk::ImageViewType::e3D;
            break;
        default:
            // TODO: log this
            break;
    }

    for (std::uint32_t i = 0; i < desc.mipLevels; i++) {
        vk::ImageViewCreateInfo viewCreateInfo{
            .image = _vkImage,
            .viewType = imageViewType,
            .format = static_cast<vk::Format>(desc.format),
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
    vk::ImageViewCreateInfo viewCreateInfo{.image = _vkImage,
        .format = static_cast<vk::Format>(_desc.format),
        .subresourceRange{
            .aspectMask = Texture::getAspectMask(_desc.format),
            .levelCount = 1,
            .layerCount = 1,
        }};

    vk::ImageView view = device.createImageView(viewCreateInfo);
    _vkImageViews.push_back(view);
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
            return vk::ImageAspectFlagBits::eDepth;
    }
}

}  // namespace okay::rhi
