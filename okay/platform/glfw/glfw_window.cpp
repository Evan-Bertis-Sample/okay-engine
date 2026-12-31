#include <okay/core/renderer/gl.hpp>
#include <okay/platform/window.hpp>

#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace okay {

struct Window::WindowImpl {
    WindowConfig cfg;
    GLFWwindow* window = nullptr;
    explicit WindowImpl(const WindowConfig& c) : cfg(c) {}
};

Window::Window(const WindowConfig& cfg) : _impl(std::make_unique<WindowImpl>(cfg)) {}
Window::~Window() = default;
Window::Window(Window&&) noexcept = default;
Window& Window::operator=(Window&&) noexcept = default;

void Window::initialize() {
    glfwSetErrorCallback([](int error, const char* description) {
        throw std::runtime_error(std::format(
            "[GLFW ERROR] Glfw failed with code {}, description: '{}'", error, description));
    });

    if (!glfwInit())
        throw std::runtime_error("glfwInit failed");

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, _impl->cfg.resizable ? GLFW_TRUE : GLFW_FALSE);

    _impl->window =
        glfwCreateWindow(_impl->cfg.width, _impl->cfg.height, _impl->cfg.title, nullptr, nullptr);

    if (!_impl->window) {
        throw std::runtime_error("glfwCreateWindow failed");
    }
}

vk::SurfaceKHR Window::createVulkanSurface(vk::Instance instance) {
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkResult result = glfwCreateWindowSurface(instance, _impl->window, nullptr, &surface);

    if (result != VK_SUCCESS) {
        throw std::runtime_error("Failed to create Vulkan surface");
    }
    return vk::SurfaceKHR{surface};
}

std::vector<const char*> Window::requiredVulkanExtensions() {
    uint32_t count = 0;
    const char** extensions = glfwGetRequiredInstanceExtensions(&count);

    if (!extensions) {
        const char* description = nullptr;
        int error = glfwGetError(&description);

        throw std::runtime_error("Vulkan extensions unavailable (GLFW error " +
                                 std::to_string(error) +
                                 "): " + (description ? description : "Unknown"));
    }

    return {extensions, extensions + count};
}

void* Window::getWindow() {
    return _impl->window;
}

bool Window::shouldClose() const {
    return _impl->window ? glfwWindowShouldClose(_impl->window) : true;
}

void Window::pollEvents() {
    glfwPollEvents();
}

void Window::swapBuffers() {
    glfwSwapBuffers(_impl->window);
}

std::uint32_t Window::width() const {
    int width = 0;
    int height = 0;
    glfwGetWindowSize(_impl->window, &width, &height);
    return width;
}

std::uint32_t Window::height() const {
    int width = 0;
    int height = 0;
    glfwGetWindowSize(_impl->window, &width, &height);
    return height;
}

void Window::destroy() {
    if (_impl->window) {
        glfwDestroyWindow(_impl->window);
        _impl->window = nullptr;
    }
    glfwTerminate();
}

}  // namespace okay
