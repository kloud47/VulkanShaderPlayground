#include "scene/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace vsp {
	
	namespace {
		constexpr float kOrbitSpeed = 0.005f;
		constexpr float kPanSpeed = 0.0015f;
		constexpr float kZoomStep = 0.9f;
		constexpr float kMaxPitch = 1.55f;
		const glm::vec3 kWorldUp(0.0f, 1.0f, 0.0f);
	}

	
	void OrbitCamera::orbit(float dxPixels, float dyPixels)
	{
		yaw	  -= dxPixels * kOrbitSpeed;
		pitch += dyPixels * kOrbitSpeed;
		pitch = std::clamp(pitch, -kMaxPitch, kMaxPitch);
	}

	void OrbitCamera::pan(float dxPixels, float dyPixels)
	{
		// The camera's own right/up directions, so "drag right" always means right ON SCREEN
		const glm::vec3 forward = glm::normalize(target - position());
		const glm::vec3 right = glm::normalize(glm::cross(forward, kWorldUp));
		const glm::vec3 up = glm::cross(right, forward);

		const float scale = distance * kPanSpeed;
		target += (-right * dxPixels + up * dyPixels) * scale;      // the scene follows the mouse
	}

	void OrbitCamera::zoom(float scrollClicks)
	{
		distance *= std::pow(kZoomStep, scrollClicks);              // multiply: smooth at any distance
		distance = std::clamp(distance, 0.2f, 100.0f);
	}

	void OrbitCamera::reset()
	{
		*this = OrbitCamera{};
	}

	glm::vec3 OrbitCamera::position() const
	{
		// Spherical -> Cartesian: yaw spins around Y, pitch tilts up, distance pushes out
		const glm::vec3 offset(std::cos(pitch) * std::sin(yaw),
			std::sin(pitch),
			std::cos(pitch) * std::cos(yaw));
		return target + offset * distance;
	}

	glm::mat4 OrbitCamera::view() const
	{
		return glm::lookAt(position(), target, kWorldUp);
	}

	glm::mat4 OrbitCamera::projection(float aspect) const
	{
		glm::mat4 proj = glm::perspective(fovY, aspect, nearZ, farZ);
		proj[1][1] *= -1.0f;											// Vulkan clip-space Y points down
		return proj;
	}
}