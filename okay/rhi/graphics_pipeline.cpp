#include "graphics_pipeline.hpp"

#include <okay/rhi/vulkan/vk_convert.hpp>

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

GraphicsPipeline::GraphicsPipeline(const GraphicsPipelineDescription& desc) : _desc(desc) {
    vk::PipelineInputAssemblyStateCreateInfo gpInputCreateInfo{
        .topology = Convert::toVkPrimitive(desc.primitiveKind)};

    // vk::GraphicsPipelineCreateInfo gpCreateInfo {
    //     .inputAssem
    // };
}

}  // namespace okay::rhi
