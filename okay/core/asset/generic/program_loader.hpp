// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// program_loader.hpp - Okay Engine

#pragma once

#include <okay/core/asset/asset.hpp>
#include <okay/rhi/device.hpp>
#include <okay/rhi/program.hpp>

namespace okay {

struct SpvShaderLoadOptions {
  rhi::RenderDevice *device;
  rhi::ShaderStage stage;

  bool operator==(const SpvShaderLoadOptions& other) const {
      return device == other.device && stage == other.stage;
  };

  bool operator<(const SpvShaderLoadOptions& other) const {
      return stage < other.stage || device < other.device;
  }
};

template <>
struct AssetLoader<rhi::Shader, SpvShaderLoadOptions> {
    static Result<rhi::Shader> loadAsset(
        const std::filesystem::path& path, const AssetIO& assetIO, SpvShaderLoadOptions options) {
        Engine.logger.info("Loading program: {}", path.string());

        std::string extension = "";
        switch (options.stage) {
            case rhi::ShaderStage::VERTEX:
                extension = "vert";
                break;
            case rhi::ShaderStage::FRAGMENT:
                extension = "frag";
                break;
            case rhi::ShaderStage::GEOMETRY:
                extension = "geo";
                break;
            case rhi::ShaderStage::COMPUTE:
                extension = "comp";
                break;

        }

        Result<std::unique_ptr<std::istream>> programStreamRes =
            assetIO.open(path.string() + "." + extension + ".spv");

        if (programStreamRes.isError()) {
            Engine.logger.error("Failed to open program: {}", path.string());
            return Result<rhi::Shader>::errorResult("Failed to open program: " + path.string());
        }

        std::unique_ptr<std::istream>& programStream = programStreamRes.valueRef();
        std::vector<std::uint8_t> programBinary(
            (std::istreambuf_iterator<char>(*programStream)),
            std::istreambuf_iterator<char>()
        );

        rhi::Program program = options.device->createProgram({
            .binary = programBinary
        });

        rhi::Shader res{
            // TODO: allow entry points to be overridable
            .name = "main",
            .stage = options.stage,
            .program = program,
        };

        return Result<rhi::Shader>::ok(res);
    }
};

}  // namespace okay
