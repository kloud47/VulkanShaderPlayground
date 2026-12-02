#pragma once

#include <glm/glm.hpp>

namespace vsp {

	class Window;

	// What the mouse did since the LAST frame. Read it once per frame.
	struct InputState {
		glm::vec2 mouseDelta{ 0.0f };   // pixels moved (+x = right, +y = down)
		float     scroll = 0.0f;        // wheel clicks (+ = scrolled away from you)
		bool      left = false;       // buttons currently held down
		bool      right = false;
		bool      middle = false;
	};

	class Input {
	public:
		// Call once per frame
		const InputState& update(Window& window);
		
	private:
		InputState  m_state;
		glm::vec2   m_lastCursor{ 0.0f };
		bool		m_firstFrame = true;	// no delta on the very first frame (no "last" position yet)

	};
}