// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// commands.hpp - Okay Engine

#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <okay/rhi/texture.hpp>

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

} // namespace okay::rhi::cmd
