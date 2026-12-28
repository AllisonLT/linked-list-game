/*
 * LinkedListGame - A Random Linked List Game
 * Copyright (C) 2026 Zi Ye
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "stb_image.h"
#include "core/Theme.hpp"
#include "core/Window.hpp"
#include <iostream>
#include <stdexcept>

namespace game::core {

Window::Window(int width, int height, const std::string& title, const Theme& theme)
    : m_Theme(theme) {
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialize GLFW");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    m_Window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!m_Window) {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }

    // Set runtime window and taskbar icon
    GLFWimage icon;
    int channels = 0;
    icon.pixels = stbi_load("assets/icon/icon.png", &icon.width, &icon.height, &channels, 4);

    if (icon.pixels) {
        glfwSetWindowIcon(m_Window, 1, &icon);
        stbi_image_free(icon.pixels);
    } else
        std::cerr << "Warning: Failed to load icon: " << stbi_failure_reason() << "\n";

    glfwMakeContextCurrent(m_Window);
    glfwSetWindowUserPointer(m_Window, this);
    glfwSetFramebufferSizeCallback(m_Window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        glfwDestroyWindow(m_Window);
        m_Window = nullptr;
        glfwTerminate();
        throw std::runtime_error("Failed to initialize GLAD");
    }

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(m_Window, &framebufferWidth, &framebufferHeight);
    updateViewport(framebufferWidth, framebufferHeight);
}

Window::~Window() {
    if (m_Window) {
        glfwDestroyWindow(m_Window);
    }
    glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(m_Window);
}

void Window::show() {
    if (!m_Window) {
        return;
    }
    glfwShowWindow(m_Window);
    glfwFocusWindow(m_Window);
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(m_Window, &framebufferWidth, &framebufferHeight);
    if (framebufferWidth > 0 && framebufferHeight > 0) {
        updateViewport(framebufferWidth, framebufferHeight);
    }
}

void Window::setTitle(const std::string& title) const {
    glfwSetWindowTitle(m_Window, title.c_str());
}

void Window::swapBuffers() {
    glfwSwapBuffers(m_Window);
}

void Window::pollEvents() {
    glfwPollEvents();
}

void Window::beginRender() {
    // Clear the physical window first so letterbox areas remain visually distinct.
    int fbWidth, fbHeight;
    glfwGetFramebufferSize(m_Window, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);
    glClearColor(
        m_Theme.canvas.letterbox.red,
        m_Theme.canvas.letterbox.green,
        m_Theme.canvas.letterbox.blue,
        1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Clear only the valid 16:9 canvas region with the game background.
    glViewport(m_Viewport.x, m_Viewport.y, m_Viewport.width, m_Viewport.height);
    glEnable(GL_SCISSOR_TEST);
    glScissor(m_Viewport.x, m_Viewport.y, m_Viewport.width, m_Viewport.height);
    glClearColor(
        m_Theme.canvas.background.red,
        m_Theme.canvas.background.green,
        m_Theme.canvas.background.blue,
        1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
}

void Window::endRender() {
    swapBuffers();
}

void Window::updateViewport(int windowWidth, int windowHeight) {
    float windowAspect = static_cast<float>(windowWidth) / static_cast<float>(windowHeight);

    if (windowAspect >= TARGET_ASPECT) {
        m_Viewport.height = windowHeight;
        m_Viewport.width = static_cast<int>(windowHeight * TARGET_ASPECT);
        m_Viewport.x = (windowWidth - m_Viewport.width) / 2;
        m_Viewport.y = 0;
    } else {
        m_Viewport.width = windowWidth;
        m_Viewport.height = static_cast<int>(windowWidth / TARGET_ASPECT);
        m_Viewport.x = 0;
        m_Viewport.y = (windowHeight - m_Viewport.height) / 2;
    }
}

void Window::framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (self) {
        self->updateViewport(width, height);
    }
}

} // namespace game::core
