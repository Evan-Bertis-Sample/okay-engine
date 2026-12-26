#include "graphics_pipeline.hpp"

#include <okay/rhi/vulkan/vk_convert.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

GraphicsPipeline::GraphicsPipeline(const GraphicsPipelineDescription& desc) : _desc(desc) {
    vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
        .topology = Convert::toVkPrimitive(desc.rasterizer.primitiveKind()),
    };

    vk::PipelineRasterizationStateCreateInfo rasterizer{
        .depthClampEnable = desc.depthBias.enableBias,
        .rasterizerDiscardEnable = false,
        .polygonMode = vk::PolygonMode::eFill,
        .cullMode = vk::CullModeFlagBits::eNone,
        .frontFace = vk::FrontFace::eCounterClockwise,
        .depthBiasEnable = desc.depthBias.enableBias,
        .depthBiasConstantFactor = desc.depthBias.constantFactor,
        .depthBiasClamp = desc.depthBias.biasClamp,
        .depthBiasSlopeFactor = desc.depthBias.slopeFactor,
        .lineWidth = 1.0f,
    };

    // Apply primitive-specific rasterization options
    if (const auto* config = std::get_if<LineRasterizerConfig>(&desc.rasterizer.config)) {
        rasterizer.lineWidth = config->width;
    }

    if (const auto* config = std::get_if<TriangleRasterizerConfig>(&desc.rasterizer.config)) {
        rasterizer.polygonMode = Convert::toVkPolygonMode(config->polygonMode);
        rasterizer.cullMode = Convert::toVkCullMode(config->cullMode);
        rasterizer.frontFace = Convert::toVkFrontFace(config->winding);
        rasterizer.lineWidth = config->lineWidth;
    }

    vk::PipelineColorBlendAttachmentState colorBlend{
        .blendEnable = desc.blend.enableBlending,
        .srcColorBlendFactor = Convert::toVkBlendFactor(desc.blend.srcColorBlend),
        .dstColorBlendFactor = Convert::toVkBlendFactor(desc.blend.destColorBlend),
        .colorBlendOp = Convert::toVkBlendOp(desc.blend.blendOp),
        .srcAlphaBlendFactor = Convert::toVkBlendFactor(desc.blend.srcAlphaBlend),
        .dstAlphaBlendFactor = Convert::toVkBlendFactor(desc.blend.destAlphaBlend),
        .alphaBlendOp = Convert::toVkBlendOp(desc.blend.alphaBlendOp),
        .colorWriteMask = Convert::toVkColorComponentMask(desc.blend.mask),
    };

    vk::PipelineColorBlendStateCreateInfo colorBlendState{
        .logicOpEnable = desc.blend.enableLogicOp,
        .logicOp = Convert::toVkLogicOp(desc.blend.logicOp),
        // TODO: Support multiple color attachments
        .attachmentCount = 1,
        .pAttachments = &colorBlend,
        // TODO: Support blend constants
        .blendConstants = {},
    };

    vk::PipelineMultisampleStateCreateInfo multiSampling{
        .rasterizationSamples = desc.multiSample.enabled
                                    ? Convert::toVkSampleCount(desc.multiSample.count)
                                    : vk::SampleCountFlagBits::e1,
        // TODO: support the rest of the options here -- kinda confused what they mean
        .sampleShadingEnable = false,
        .minSampleShading = 0.0f,
        .pSampleMask = nullptr,
        .alphaToCoverageEnable = false,
        .alphaToOneEnable = false,
    };

    vk::PipelineLayoutCreateInfo layoutCI{
        .setLayoutCount = 0,
        .pSetLayouts = nullptr,
        .pushConstantRangeCount = 0,
        .pPushConstantRanges = nullptr,
    };

    // TODO: Create the pipeline layout using vk::Device
    vk::PipelineLayout layout{};

    vk::PipelineDepthStencilStateCreateInfo depthStencil{
        .depthTestEnable = desc.depthTest.enableDepthTest,
        .depthWriteEnable = desc.depthTest.writeDepth,
        .depthCompareOp = Convert::toVkCompareOp(desc.depthTest.depthCompareOp),
        .depthBoundsTestEnable = desc.depthTest.enableDepthsBoundsTest,
        // TODO: Support stencil operations
        .stencilTestEnable = desc.stencilTest.enableStencilTest,
        .front = {},
        .back = {},
        .minDepthBounds = desc.depthTest.minDepthBounds,
        .maxDepthBounds = desc.depthTest.maxDepthBounds,
    };

    // TODO: Describe rendering attachment formats in GraphicsPipelineDescription
    vk::Format colorFormat = Convert::toVkFormat(desc.colorFormat);
    vk::Format depthStencilFormat = Convert::toVkFormat(desc.depthStencilFormat);

    vk::PipelineRenderingCreateInfo renderInfo{
        .viewMask = 0,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &colorFormat,
        .depthAttachmentFormat =
            desc.depthTest.enableDepthTest ? depthStencilFormat : vk::Format::eUndefined,
        .stencilAttachmentFormat =
            desc.stencilTest.enableStencilTest ? depthStencilFormat : vk::Format::eUndefined,
    };
}

}  // namespace okay::rhi
