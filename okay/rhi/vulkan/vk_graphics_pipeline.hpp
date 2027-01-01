// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_graphics_pipeline.hpp - Okay Engine

#pragma once

#include <okay/rhi/descriptor.hpp>
#include <okay/rhi/program.hpp>
#include <okay/rhi/texture.hpp>

#include <cstdint>
#include <variant>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_core.h>

namespace okay::rhi {

// Rasterizer options

enum class DrawPrimitiveKind : std::uint8_t {
    POINT_LIST = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_POINT_LIST),
    LINE_LIST = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_LINE_LIST),
    LINE_STRIP = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_LINE_STRIP),
    TRIANGLE_LIST = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST),
    TRIANGLE_STRIP = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP),
    TRIANGLE_FAN = static_cast<std::uint8_t>(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN),
};

enum class CullMode : std::uint8_t {
    NONE = static_cast<std::uint8_t>(VK_CULL_MODE_NONE),
    FRONT = static_cast<std::uint8_t>(VK_CULL_MODE_FRONT_BIT),
    BACK = static_cast<std::uint8_t>(VK_CULL_MODE_BACK_BIT),
    BOTH = static_cast<std::uint8_t>(VK_CULL_MODE_FRONT_AND_BACK),
};

enum class PolygonMode : std::uint8_t {
    FILL = static_cast<std::uint8_t>(VK_POLYGON_MODE_FILL),
    LINE = static_cast<std::uint8_t>(VK_POLYGON_MODE_LINE),
    POINT = static_cast<std::uint8_t>(VK_POLYGON_MODE_POINT),
};

enum class Winding : std::uint8_t {
    CCW = static_cast<std::uint8_t>(VK_FRONT_FACE_COUNTER_CLOCKWISE),
    CW = static_cast<std::uint8_t>(VK_FRONT_FACE_CLOCKWISE),
};

struct PointRasterizerConfig {
    DrawPrimitiveKind getKind() const {
        return DrawPrimitiveKind::POINT_LIST;
    }
};

struct LineRasterizerConfig {
    enum class Kind { LIST, STRIP };

    Kind kind{Kind::LIST};
    float width{1.0f};

    DrawPrimitiveKind getKind() const {
        switch (kind) {
            case Kind::LIST:
                return DrawPrimitiveKind::LINE_LIST;
            case Kind::STRIP:
                return DrawPrimitiveKind::LINE_STRIP;
            default:
                throw std::runtime_error("Unable to get kind!");
        }
    }
};

struct TriangleRasterizerConfig {
    enum Kind { LIST, STRIP, FAN };

    Kind kind{Kind::LIST};
    CullMode cullMode{CullMode::BACK};
    PolygonMode polygonMode{PolygonMode::FILL};
    Winding winding{Winding::CCW};
    float lineWidth{1.0f};

    DrawPrimitiveKind getKind() const {
        switch (kind) {
            case Kind::LIST:
                return DrawPrimitiveKind::TRIANGLE_LIST;
            case Kind::STRIP:
                return DrawPrimitiveKind::TRIANGLE_STRIP;
            case Kind::FAN:
                return DrawPrimitiveKind::TRIANGLE_FAN;
            default:
                throw std::runtime_error("Unable to get kind!");
        }
    }
};

struct RasterizerConfig {
    std::variant<PointRasterizerConfig, LineRasterizerConfig, TriangleRasterizerConfig> config{
        TriangleRasterizerConfig{}};

    DrawPrimitiveKind primitiveKind() const {
        return std::visit(
            [](auto&& c) {
                return c.getKind();
            },
            config);
    }
};

// Depth options

struct DepthBias {
    bool enableBias{false};
    bool enableClamp{false};
    float constantFactor{1.0f};
    float biasClamp{1.0f};
    float slopeFactor{1.0f};
};

enum class CompareOp : std::uint8_t {
    NEVER = static_cast<std::uint8_t>(VK_COMPARE_OP_NEVER),
    LESS = static_cast<std::uint8_t>(VK_COMPARE_OP_LESS),
    EQUAL = static_cast<std::uint8_t>(VK_COMPARE_OP_EQUAL),
    LESS_OR_EQUAL = static_cast<std::uint8_t>(VK_COMPARE_OP_LESS_OR_EQUAL),
    GREATER = static_cast<std::uint8_t>(VK_COMPARE_OP_GREATER),
    NOT_EQUAL = static_cast<std::uint8_t>(VK_COMPARE_OP_NOT_EQUAL),
    GREATER_OR_EQUAL = static_cast<std::uint8_t>(VK_COMPARE_OP_GREATER_OR_EQUAL),
    ALWAYS = static_cast<std::uint8_t>(VK_COMPARE_OP_ALWAYS),
};

struct DepthTestConfig {
    bool enableDepthTest{true};
    bool writeDepth{true};
    CompareOp depthCompareOp{CompareOp::LESS};
    bool enableDepthsBoundsTest{false};
    float minDepthBounds{0.0f};
    float maxDepthBounds{1.0f};
};

// Stencil options
// TODO: do this

struct StencilTestConfig {
    bool enableStencilTest{false};
};

// Color blend options

// TODO: I realized that I accidently ported over VkPopelineColorBlendAttachmentState

enum class BlendFactor : std::uint8_t {
    ZERO = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ZERO),
    ONE = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE),
    SRC_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_SRC_COLOR),
    ONE_MINUS_SRC_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR),
    DST_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_DST_COLOR),
    ONE_MINUS_DST_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR),
    SRC_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_SRC_ALPHA),
    ONE_MINUS_SRC_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA),
    DST_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_DST_ALPHA),
    ONE_MINUS_DST_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA),
    CONSTANT_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_CONSTANT_COLOR),
    ONE_MINUS_CONSTANT_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR),
    CONSTANT_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_CONSTANT_ALPHA),
    ONE_MINUS_CONSTANT_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA),
    SRC_ALPHA_SATURATE = static_cast<std::uint8_t>(VK_BLEND_FACTOR_SRC_ALPHA_SATURATE),
    SRC1_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_SRC1_COLOR),
    ONE_MINUS_SRC1_COLOR = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR),
    SRC1_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_SRC1_ALPHA),
    ONE_MINUS_SRC1_ALPHA = static_cast<std::uint8_t>(VK_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA),
};

enum class BlendOp : std::uint8_t {
    ADD = static_cast<std::uint8_t>(VK_BLEND_OP_ADD),
    SUBTRACT = static_cast<std::uint8_t>(VK_BLEND_OP_SUBTRACT),
    REVERSE_SUBTRACT = static_cast<std::uint8_t>(VK_BLEND_OP_REVERSE_SUBTRACT),
    MIN = static_cast<std::uint8_t>(VK_BLEND_OP_MIN),
    MAX = static_cast<std::uint8_t>(VK_BLEND_OP_MAX),
};

enum class LogicOp : std::uint8_t {
    CLEAR = static_cast<std::uint8_t>(VK_LOGIC_OP_CLEAR),
    AND = static_cast<std::uint8_t>(VK_LOGIC_OP_AND),
    AND_REVERSE = static_cast<std::uint8_t>(VK_LOGIC_OP_AND_REVERSE),
    COPY = static_cast<std::uint8_t>(VK_LOGIC_OP_COPY),
    AND_INVERTED = static_cast<std::uint8_t>(VK_LOGIC_OP_AND_INVERTED),
    NO_OP = static_cast<std::uint8_t>(VK_LOGIC_OP_NO_OP),
    XOR = static_cast<std::uint8_t>(VK_LOGIC_OP_XOR),
    OR = static_cast<std::uint8_t>(VK_LOGIC_OP_OR),
    NOR = static_cast<std::uint8_t>(VK_LOGIC_OP_NOR),
    EQUIVALENT = static_cast<std::uint8_t>(VK_LOGIC_OP_EQUIVALENT),
    INVERT = static_cast<std::uint8_t>(VK_LOGIC_OP_INVERT),
    OR_REVERSE = static_cast<std::uint8_t>(VK_LOGIC_OP_OR_REVERSE),
    COPY_INVERTED = static_cast<std::uint8_t>(VK_LOGIC_OP_COPY_INVERTED),
    OR_INVERTED = static_cast<std::uint8_t>(VK_LOGIC_OP_OR_INVERTED),
    NAND = static_cast<std::uint8_t>(VK_LOGIC_OP_NAND),
    SET = static_cast<std::uint8_t>(VK_LOGIC_OP_SET),
};

struct ColorComponentMask {
    bool r : 1 {true};
    bool g : 1 {true};
    bool b : 1 {true};
    bool a : 1 {true};
};

struct ColorBlendConfig {
    bool enableBlending{false};
    BlendFactor srcColorBlend{BlendFactor::ONE};
    BlendFactor destColorBlend{BlendFactor::ZERO};
    BlendOp blendOp{BlendOp::ADD};
    BlendFactor srcAlphaBlend{BlendFactor::ONE};
    BlendFactor destAlphaBlend{BlendFactor::ZERO};
    BlendOp alphaBlendOp{BlendOp::ADD};
    ColorComponentMask mask{};
    bool enableLogicOp{false};
    LogicOp logicOp{LogicOp::COPY};
};

// Multisample options

enum class MultiSampleCount {
    COUNT_1 = 1,
    COUNT_2 = 2,
    COUNT_4 = 4,
    COUNT_8 = 8,
    COUNT_16 = 16,
    COUNT_32 = 32,
    COUNT_64 = 64
};

struct MultiSampleConfig {
    bool enabled{false};
    MultiSampleCount count{MultiSampleCount::COUNT_1};
};

// Layout

class PipelineLayout {
   public:
    PipelineLayout() {}
    PipelineLayout(vk::PipelineLayout layout) : _layout(layout) {};

    vk::PipelineLayout toVk() const {
        return _layout;
    }

   private:
    vk::PipelineLayout _layout;
};

// Graphics pipeline

struct GraphicsPipelineDescription {
    RasterizerConfig rasterizer;
    DepthTestConfig depthTest;
    DepthBias depthBias;
    StencilTestConfig stencilTest;
    MultiSampleConfig multiSample;
    ColorBlendConfig blend;

    TextureFormat colorFormat{TextureFormat::RGBA8_UNORM};
    TextureFormat depthStencilFormat{TextureFormat::D24_UNORM_S8_UINT};

    std::vector<Shader> stages;
    std::vector<DescriptorLayout> layouts;
    std::vector<PushConstantDesc> pushConstants;
};

class CommandBuffer;

class GraphicsPipeline {
   public:
    GraphicsPipeline() {}
    GraphicsPipeline(vk::Device device, const GraphicsPipelineDescription& desc);

    void bind(CommandBuffer& cb);

    PipelineLayout getLayout() {
        return PipelineLayout(_vkLayout);
    }

    vk::Pipeline toVk() const {
        return _vkPipeline;
    }

    const GraphicsPipelineDescription& desc() const {
        return _desc;
    };

   private:
    GraphicsPipelineDescription _desc;
    vk::Pipeline _vkPipeline;
    vk::PipelineLayout _vkLayout;
};

}  // namespace okay::rhi
