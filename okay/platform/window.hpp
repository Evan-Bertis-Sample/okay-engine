// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// window.hpp - Okay Engine

#pragma once

#include <memory>
#include <vulkan/vulkan.hpp>

namespace okay {

struct WindowConfig {
    int width{800};
    int height{600};
    const char* title{"Okay Window"};
    bool resizable{true};
    bool vsync{false};
};

class Window {
   public:
    explicit Window(const WindowConfig& cfg);
    ~Window();  // non-virtual dtor is fine (no inheritance)
    Window(Window&&) noexcept;
    Window& operator=(Window&&) noexcept;

    void initialize();
    std::vector<const char*> requiredVulkanExtensions();
    vk::SurfaceKHR createVulkanSurface(vk::Instance instance);

    bool shouldClose() const;
    void pollEvents();
    void swapBuffers();
    void destroy();
    void* getWindow();

    std::uint32_t width() const;
    std::uint32_t height() const;

   private:
    struct WindowImpl;                  // defined in the backend .cpp
    std::unique_ptr<WindowImpl> _impl;  // opaque to callers
};

}  // namespace okay
