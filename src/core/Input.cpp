#include "Input.h"
#include "core/Window.h"


const vsp::InputState& vsp::Input::update(Window& window)
{
    // TODO: insert return statement here
    GLFWwindow* w = window.handle();

    // Cursor position in pixels; the DELTA is what cameras care about
    double x = 0.0, y = 0.0;
    glfwGetCursorPos(w, &x, &y);
    const glm::vec2 cursor(static_cast<float>(x), static_cast<float>(y));

    m_state.mouseDelta = m_firstFrame ? glm::vec2{ 0.0f } : cursor - m_lastCursor;
    m_lastCursor = cursor;
    m_firstFrame = false;
    
    m_state.left = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    m_state.right = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    m_state.middle = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS;

    m_state.scroll = window.consumeScrollDelta();   // the wheel only arrives through a callback
    return m_state;
}
