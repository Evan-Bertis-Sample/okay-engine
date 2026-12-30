// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// commands.hpp - Okay Engine

#pragma once

#include <okay/rhi/buffer.hpp>
#include <okay/rhi/graphics_pipeline.hpp>
#include <okay/rhi/texture.hpp>
#include <okay/rhi/types.hpp>
#include <okay/util/option.hpp>

#include <cstdint>
#include <glm/glm.hpp>
#include <type_traits>

namespace okay::rhi::cmd {

// TODO: Add a custom validation layer that sits above graphics API
// For example, checks on blit that src & dest have the proper flags set
// Right now I am very dependent on the Vk Validation layers for development,
// which won't be true when implementing a different API. Ideally,
// we implement the lowest common denominator of checks required for these
// commands to succeed on the supported graphics APIs, and we ensure
// that if they pass okay rhi's checks, they will pass the graphic's API's
// We may need to add additional logic to ensure so (see vk_command_impl.hpp's blit impl)

struct SetViewport {
    float width;
    float height;
    float minDepth{0.0f};
    float maxDepth{1.0f};
};

struct SetClip {
    std::uint32_t width;
    std::uint32_t height;
};

struct ClearColor {
    Texture texture;
    glm::vec4 color;
};

struct BeginRendering {
    // TODO: support MSSA (need additional attachment of proper size)
    // probably make a structure over Texture that you can pass in some additional config
    // (and it will make the image for you!)
    const GraphicsPipelineDescription& gpDesc;
    Texture color;
    Texture depth;
    Texture stencil;
};

struct EndRendering {};

struct Blit {
    Texture src;
    Texture dest;
    glm::vec<3, std::int32_t> srcOffset{0, 0, 0};
    Option<glm::vec<3, std::uint32_t>> srcSize;
    glm::vec<3, std::int32_t> destOffset{0, 0, 0};
    Option<glm::vec<3, std::uint32_t>> destSize;
};

struct DrawIndexed {
    std::uint32_t vertexCount;
    std::uint32_t instanceCount;
    std::uint32_t firstIndex;
    std::int32_t vertexOffset{0};
    std::uint32_t firstInstance;
};

struct CopyBuffer {
    Buffer src;
    Buffer dest;
    std::uint32_t srcOffset{0};
    std::uint32_t destOffset{0};
    Option<std::uint32_t> size;
};

struct BindVertexBuffer {
    Buffer vertexBuffer;
};

struct BindIndexBuffer {
    Buffer indexBuffer;
    IndexType type{IndexType::UINT32};
};

struct PushConstantPayload {
    // guaranteed minimum according to Vulkan spec
    static constexpr std::size_t MAX_PUSH_CONSTANT_SIZE = 128;
    std::array<std::uint8_t, MAX_PUSH_CONSTANT_SIZE> data;
    std::uint32_t offset;

    template <typename T>
    PushConstantPayload(T value, std::uint32_t offset) : offset(offset) {
        static_assert(sizeof(T) < MAX_PUSH_CONSTANT_SIZE, "T must be < MAX_PUSH_CONSTANT_SIZE");
        static_assert(std::is_trivially_copy_constructible_v<T>,
            "Push constants must be easily byte-copyable!");
        std::memcpy(data.data(), &value, sizeof(T));
    }
};

struct PushConstant {
    PushConstantPayload data;
    ShaderStage stage;
    PipelineLayout layout;
};

}  // namespace okay::rhi::cmd

namespace okay::rhi {

// clang-format off
using Command =
    std::variant<
        cmd::SetViewport,
        cmd::SetClip,
        cmd::ClearColor,
        cmd::Blit,
        cmd::DrawIndexed,
        cmd::BeginRendering,
        cmd::EndRendering,
        cmd::CopyBuffer,
        cmd::BindVertexBuffer,
        cmd::BindIndexBuffer,
        cmd::PushConstant
    >;
//clang-format on

} // namespace okay::rhi
