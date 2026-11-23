#pragma once

#include <vulkan/vulkan.h>
#include <glm/glm.hpp>

#include <array>
#include <cstddef>   // offsetof

namespace vsp {

	// The ONE vertex layout of this project (ARCHITECTURE.md §7.2).
	// Every mesh (quad now, primitives and models in Phase 5) uses it, so every shader can rely on it.
	struct Vertex {
		glm::vec3 position;   // location 0
		glm::vec3 normal;     // location 1
		glm::vec2 uv;         // location 2
		glm::vec4 tangent;    // location 3
	};

	// "Vertices come from buffer binding 0, one Vertex after another"
	inline VkVertexInputBindingDescription vertexBinding()
	{
		VkVertexInputBindingDescription binding{};
		binding.binding = 0;
		binding.stride = sizeof(Vertex);               // bytes from one vertex to the next (48)
		binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;  // advance once per vertex (not per instance)
		return binding;
	}

	// "location N is this many floats, starting at this byte inside a Vertex"
	inline std::array<VkVertexInputAttributeDescription, 4> vertexAttributes()
	{
		return { {
			{ 0, 0, VK_FORMAT_R32G32B32_SFLOAT,    static_cast<uint32_t>(offsetof(Vertex, position)) },
			{ 1, 0, VK_FORMAT_R32G32B32_SFLOAT,    static_cast<uint32_t>(offsetof(Vertex, normal)) },
			{ 2, 0, VK_FORMAT_R32G32_SFLOAT,       static_cast<uint32_t>(offsetof(Vertex, uv)) },
			{ 3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, static_cast<uint32_t>(offsetof(Vertex, tangent)) },
		} };   // { location, binding, format, offset }
	}

}
