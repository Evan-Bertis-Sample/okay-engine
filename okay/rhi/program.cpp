#include "program.hpp"
#include "vulkan/vulkan.hpp"

#include <vulkan/vulkan.hpp>

namespace okay::rhi {

Program::Program(vk::Device device, ProgramDescription desc) {
    vk::ShaderModuleCreateInfo shaderCreateInfo {
        .codeSize = desc.binary.size(),
        .pCode = reinterpret_cast<uint32_t*>(desc.binary.data())
    };
    _vkModule = device.createShaderModule(shaderCreateInfo);
}

} // namespace okay::rhi
