#include "graphics_pipeline.hpp"

#include "vulkan/vulkan.hpp"

#include <okay/rhi/command_buffer.hpp>
#include <okay/rhi/vulkan/vk_convert.hpp>

#include <algorithm>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

GraphicsPipeline::GraphicsPipeline(vk::Device device, const GraphicsPipelineDescription& desc)
    : _desc(desc) {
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

    vk::PipelineVertexInputStateCreateInfo vertexInput{
        .vertexBindingDescriptionCount = 0,
        .vertexAttributeDescriptionCount = 0,
    };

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

    std::vector<vk::DescriptorSetLayout> dsLayouts;
    dsLayouts.reserve(desc.layouts.size());
    std::transform(
        desc.layouts.begin(),
        desc.layouts.end(),
        std::back_inserter(dsLayouts),
        [](const DescriptorLayout &dLayout) -> vk::DescriptorSetLayout {
            return dLayout.toVk();
        }
    );

    std::vector<vk::PushConstantRange> pcRanges;
    dsLayouts.reserve(desc.pushConstants.size());
    std::transform(
        desc.pushConstants.begin(),
        desc.pushConstants.end(),
        std::back_inserter(pcRanges),
        [](const PushConstantDesc & pcDesc) -> vk::PushConstantRange {
            return vk::PushConstantRange {
                .stageFlags = Convert::toVkShaderStage(pcDesc.stage),
                .offset = pcDesc.offset,
                .size = pcDesc.size,
            };
        }
    );

    vk::PipelineLayoutCreateInfo layoutCI{
        .setLayoutCount = static_cast<std::uint32_t>(desc.layouts.size()),
        .pSetLayouts = dsLayouts.data(),
        .pushConstantRangeCount = static_cast<std::uint32_t>(desc.pushConstants.size()),
        .pPushConstantRanges = pcRanges.data(),
    };

    _vkLayout = device.createPipelineLayout(layoutCI);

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

    auto dynamicStates = std::to_array<vk::DynamicState>({
        vk::DynamicState::eScissor,
        vk::DynamicState::eViewport,
    });

    vk::PipelineDynamicStateCreateInfo dynamic{
        .dynamicStateCount = static_cast<std::uint32_t>(dynamicStates.size()),
        .pDynamicStates = dynamicStates.data(),
    };

    std::vector<vk::PipelineShaderStageCreateInfo> stages;
    stages.reserve(desc.stages.size());

    std::transform(desc.stages.begin(),
        desc.stages.end(),
        std::back_inserter(stages),
        [](const Shader& stage) -> vk::PipelineShaderStageCreateInfo {
            return {
                .flags = {},  // TODO: I don't know what these options do lol
                .stage = Convert::toVkShaderStage(stage.stage),
                .module = stage.program.toVk(),
                .pName = stage.name.c_str(),
            };
        });

    vk::PipelineViewportStateCreateInfo viewportState{
        .viewportCount = 1,
        .pViewports = nullptr,  // ignored b/c viewport is dynamic
        .scissorCount = 1,
        .pScissors = nullptr,  // ignored b/c scissor is dynamic
    };

    vk::GraphicsPipelineCreateInfo gpCreateInfo{
        .pNext = &renderInfo,
        .flags = {},  // TODO
        .stageCount = static_cast<std::uint32_t>(desc.stages.size()),
        .pStages = stages.data(),
        .pVertexInputState = &vertexInput,
        .pInputAssemblyState = &inputAssembly,
        .pTessellationState = {},  // no support for tesselation for now...
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &multiSampling,
        .pDepthStencilState = &depthStencil,
        .pColorBlendState = &colorBlendState,
        .pDynamicState = &dynamic,
        .layout = _vkLayout,
        .renderPass = {},          // TODO
        .basePipelineHandle = {},  // TODO
        .basePipelineIndex = {},   // TODO
    };

    auto res = device.createGraphicsPipelines(VK_NULL_HANDLE, gpCreateInfo);
    if (!res.has_value()) {
        throw std::runtime_error("Unable to create graphics pipeline!");
    }

    _vkPipeline = res.value[0];
}

void GraphicsPipeline::bind(CommandBuffer& cb) {
    vk::CommandBuffer vkCb = cb.toVk();
    vkCb.bindPipeline(vk::PipelineBindPoint::eGraphics, _vkPipeline);
}

}  // namespace okay::rhi
