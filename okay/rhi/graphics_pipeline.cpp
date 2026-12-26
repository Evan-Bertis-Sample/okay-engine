#include "graphics_pipeline.hpp"

#include <okay/rhi/vulkan/vk_convert.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

GraphicsPipeline::GraphicsPipeline(const GraphicsPipelineDescription& desc) : _desc(desc) {
    vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
        .topology = Convert::toVkPrimitive(desc.rasterizer.primitiveKind()),
        // TODO: look into what this does?
        .primitiveRestartEnable = false
    };

    vk::PipelineRasterizationStateCreateInfo rasterizer {

    };

    vk::PipelineColorBlendAttachmentState colorBlend {

    };

    vk::PipelineMultisampleStateCreateInfo multiSampling {

    };

    vk::PipelineLayout layout {

    };

    vk::PipelineDepthStencilStateCreateInfo depthStencil {

    };

    vk::PipelineRenderingCreateInfo renderInfo {

    };

    // vk::GraphicsPipelineCreateInfo gpCreateInfo {
    //     .inputAssem
    // };
}

}  // namespace okay::rhi
