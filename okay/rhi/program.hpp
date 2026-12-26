// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// program.hpp - Okay Engine

#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

class Program {
   public:
    vk::ShaderModule toVk() const {
        return _vkModule;
    }

   private:
    vk::ShaderModule _vkModule;
};

enum class ShaderStage : std::uint8_t {
    VERTEX = static_cast<std::uint8_t>(VK_SHADER_STAGE_VERTEX_BIT),
    GEOMETRY = static_cast<std::uint8_t>(VK_SHADER_STAGE_GEOMETRY_BIT),
    FRAGMENT = static_cast<std::uint8_t>(VK_SHADER_STAGE_FRAGMENT_BIT),
    COMPUTE = static_cast<std::uint8_t>(VK_SHADER_STAGE_COMPUTE_BIT),
};

class Shader {
   public:
    ShaderStage stage;
    Program program;
    std::string name;
};

}  // namespace okay::rhi
