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

#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <array>

namespace game::core {

class Window;

class Input {
public:
    static void init(Window* window);
    static void update();

    // Virtual canvas coordinates (0..1920, 0..1080)
    static glm::vec2 getMousePosition();
    static bool isMouseButtonDown(int button);
    static bool isMouseButtonJustPressed(int button);
    static bool isMouseButtonJustReleased(int button);
    static bool isKeyDown(int key);
    static bool isKeyJustPressed(int key);
    static bool isMouseInsideCanvas();
    static float getScrollDeltaY();

private:
    static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
    static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
    static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
    static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);

    static inline Window* s_Window = nullptr;
    static inline glm::vec2 s_RawMousePos{0.0f};
    static inline glm::vec2 s_VirtualMousePos{0.0f};
    static inline bool s_MouseInCanvas = true;
    static inline float s_ScrollDeltaY = 0.0f;

    static inline std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> s_MouseButtonsCurrent{};
    static inline std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> s_MouseButtonsPrevious{};

    static inline std::array<bool, GLFW_KEY_LAST + 1> s_KeysCurrent{};
    static inline std::array<bool, GLFW_KEY_LAST + 1> s_KeysPrevious{};
};

} // namespace game::core
