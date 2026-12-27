// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// commands.hpp - Okay Engine

#pragma once

#include <okay/rhi/texture.hpp>
#include <okay/util/option.hpp>

#include <cstdint>
#include <glm/glm.hpp>

namespace okay::rhi::cmd {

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
    Texture color;
    Texture depth;
    Texture stencil;
};

struct EndRendering {

};

struct Blit {
    Texture src;
    Texture dest;
    glm::vec<3, std::int32_t> srcOffset{0, 0, 0};
    Option<glm::vec<3, std::uint32_t>> srcSize;
    glm::vec<3, std::int32_t> destOffset{0, 0, 0};
    Option<glm::vec<3, std::uint32_t>> destSize;
};

struct Draw {
  std::uint32_t vertexCount;
  std::uint32_t instanceCount;
  std::uint32_t firstVertex;
  std::uint32_t firstInstance;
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
        cmd::Draw,
        cmd::BeginRendering,
        cmd::EndRendering
    >;
//clang-format on

} // namespace okay::rhi
