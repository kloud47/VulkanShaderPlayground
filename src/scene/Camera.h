#pragma once

#include <glm/glm.hpp>

namespace vsp {
	// A camera that circles around a target point, like the viewport in Maya, Blender or Unreal.
	//
	//              camera  ●
	//                     ╱ ← distance
	//          pitch ↕   ╱
	//                   ● target
	//              yaw ↻ (around the world Y axis)

	class OrbitCamera {
	public:
		void orbit(float dxPixels, float dyPixels);   // left drag:   circle around the target
		void pan(float dxPixels, float dyPixels);     // right drag:  slide the target sideways/up
		void zoom(float scrollClicks);                // mouse wheel: move closer / further
		void reset();

		glm::vec3 position() const;                   // where the camera is, in world space
		glm::mat4 view() const;                       // world  -> camera
		glm::mat4 projection(float aspect) const;     // camera -> clip (Vulkan-ready: Y flipped)

		glm::vec3 target{ 0.0f };                     // the point we orbit around
		float     distance = 3.0f;                    // how far the camera is from the target
		float     yaw = 0.6f;                    // radians, around world Y (0 = camera on +Z)
		float     pitch = 0.4f;                    // radians, up/down (0 = level)

		float     fovY = glm::radians(60.0f);        // vertical field of view
		float     nearZ = 0.05f;                      // nothing closer than this is drawn
		float     farZ = 100.0f;                     // nothing further than this is drawn
	};
}