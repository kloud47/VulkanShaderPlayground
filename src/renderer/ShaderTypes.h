#pragma once

// C++ mirrors of the data blocks the shaders read.
// They must match the GLSL declarations BYTE FOR BYTE: same order, same sizes, same padding.

#include <glm/glm.hpp>

namespace vsp {

	// set = 0, binding = 0: uniform FrameUBO. Updated once per frame. (std140 layout rules)
	struct FrameUBO {
		glm::mat4 view;          // offset   0: world  -> camera
		glm::mat4 proj;          // offset  64: camera -> clip
		glm::mat4 viewProj;      // offset 128: proj * view, precomputed
		glm::vec4 cameraPos;     // offset 192: xyz = camera position in world space (w unused)
		glm::vec2 resolution;    // offset 208: swapchain size in pixels
		float     time;          // offset 216: seconds since start
		float     deltaTime;     // offset 220: seconds since the last frame
	};
	static_assert(sizeof(FrameUBO) == 224, "FrameUBO must match the GLSL std140 block");

	// push_constant: per draw. Only the model matrix for now (ARCHITECTURE.md 7.3).
	struct MeshPushConstants {
		glm::mat4 model;         // object -> world
	};
	static_assert(sizeof(MeshPushConstants) == 64, "MeshPushConstants must match the GLSL block");

}


//     C++   renderer / ShaderTypes.h                            GLSL   mesh.vert / mesh.frag
//  ┌──────────────────────────────────┐                    ┌──────────────────────────────────┐
//  │ struct FrameUBO {
//	│														│ layout(set = 0, binding = 0)     │
//	│   glm::mat4 view;        //   0  │  ═══════►			│ uniform FrameUBO {               │
//	│   glm::mat4 proj;        //  64  │  same bytes		│   mat4  view;                    │
//	│   glm::mat4 viewProj;    // 128  │  same order		│   mat4  proj;                    │
//	│   glm::vec4 cameraPos;   // 192  │					│   mat4  viewProj;                │
//	│   glm::vec2 resolution;  // 208  │					│   vec4  cameraPos;               │
//	│   float     time;        // 216  │					│   vec2  resolution;              │
//	│   float     deltaTime;   // 220  │					│   float time;                    │
//	│
//  │    };                    // =224 │					│   float deltaTime;               │
//  └──────────────────────────────────┘                    │ } frame;                         │
//  └──────────────────────────────────┘