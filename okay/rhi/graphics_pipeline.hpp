// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// graphics_pipeline.hpp - Okay Engine

#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

enum class DrawPrimitiveKind {
    POINT_LIST = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_POINT_LIST),
    LINE_LIST = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_LINE_LIST),
    LINE_STRIP = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP),
    TRIANGLE_LIST = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST),
    TRIANGLE_STRIP = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP),
    TRIANGLE_FAN = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN),
};

struct GraphicsPipelineDescription {
    DrawPrimitiveKind primitiveKind;
};

class GraphicsPipeline {
   public:
    GraphicsPipeline(const GraphicsPipelineDescription& desc);

   private:
    GraphicsPipelineDescription _desc;
};

}  // namespace okay::rhi
