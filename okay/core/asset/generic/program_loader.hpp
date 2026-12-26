// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// program_loader.hpp - Okay Engine

#pragma once

#include <okay/core/asset/asset.hpp>
#include <okay/rhi/device.hpp>
#include <okay/rhi/program.hpp>

namespace okay {

struct SpvProgramLoadOptions {
  rhi::RenderDevice *device;
  rhi::ShaderStage stage;
};

template <>
struct AssetLoader<rhi::Program, SpvProgramLoadOptions> {
    static Result<rhi::Program> loadAsset(
        const std::filesystem::path& path, const AssetIO& assetIO, SpvProgramLoadOptions options) {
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
            return Result<rhi::Program>::errorResult("Failed to open program: " + path.string());
        }

        std::unique_ptr<std::istream>& programStream = programStreamRes.valueRef();
        std::vector<std::uint8_t> programBinary(
            (std::istreambuf_iterator<char>(*programStream)),
            std::istreambuf_iterator<char>()
        );


        return Result<rhi::Program>::ok(options.device->createProgram({.binary = programBinary}));
    }
};

}  // namespace okay
