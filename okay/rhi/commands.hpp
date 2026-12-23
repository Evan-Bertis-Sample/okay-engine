// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// commands.hpp - Okay Engine

#pragma once

#include <cstdint>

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

} // namespace okay::rhi::cmd
