// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// vk_program.hpp - Okay Engine

#pragma once

#include <cstdint>
#include <vulkan/vulkan.hpp>

namespace okay::rhi {

struct ProgramDescription {
    std::span<uint8_t> binary;
};

class Program {
   public:
    Program() {}
    Program(vk::Device device, ProgramDescription desc);

    vk::ShaderModule toVk() const {
        return _vkModule;
    }

   private:
    vk::ShaderModule _vkModule;
};

enum class ShaderStage : std::uint8_t {
    VERTEX = static_cast<std::uint8_t>(VK_SHADER_STAGE_VERTEX_BIT),
    FRAGMENT = static_cast<std::uint8_t>(VK_SHADER_STAGE_FRAGMENT_BIT),
    GEOMETRY = static_cast<std::uint8_t>(VK_SHADER_STAGE_GEOMETRY_BIT),
    COMPUTE = static_cast<std::uint8_t>(VK_SHADER_STAGE_COMPUTE_BIT),
};

class Shader {
   public:
    std::string name{"Program"};
    ShaderStage stage{ShaderStage::VERTEX};
    Program program;
};

}  // namespace okay::rhi
