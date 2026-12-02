#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace vsp {

	// Where an object is, how it's turned and how big it is: the "Transform" block you know from
	// Unity's Inspector or Unreal's Details panel. matrix() turns it into the model matrix.
	struct Transform {
		glm::vec3 position{ 0.0f };
		glm::vec3 rotationDeg{ 0.0f };   // Euler angles in DEGREES (the UI shows degrees)
		glm::vec3 scale{ 1.0f };

		glm::mat4 matrix() const
		{
			// Built left to right, applied to the vertex right to left (lesson 3.1):
			//   scale first, then rotate (Y, then X, then Z), then move into place
			glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
			m = glm::rotate(m, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
			m = glm::rotate(m, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
			m = glm::rotate(m, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
			return glm::scale(m, scale);
		}
	};

}
