#pragma once

#include "renderer/RenderSettings.h"
#include "scene/Transform.h"

#include <array>
#include <cstddef>

namespace vsp {

	class OrbitCamera;

	// Everything the panels can edit, in one place. The Application owns it; the UI changes it;
	// the renderer reads it. (Phase 5 adds the mesh choice, Phase 6 the texture, Phase 7 the shader.)
	struct PlaygroundState {
		Transform      object;
		bool           autoSpin  = true;
		float          spinSpeed = 30.0f;   // degrees per second, around Y
		RenderSettings render;
		bool           showDemo  = false;   // ImGui's demo window: a catalog of every widget
	};

	// The "Playground" window: stats, object, camera and rendering sections.
	class PlaygroundUI {
	public:
		void draw(PlaygroundState& state, OrbitCamera& camera, const RendererInfo& info, float dtSeconds);

	private:
		void statsSection(const RendererInfo& info, float dtSeconds);
		void objectSection(PlaygroundState& state);
		void cameraSection(OrbitCamera& camera);
		void renderingSection(PlaygroundState& state);

		std::array<float, 120> m_frameMs{};   // the last 120 frame times, for the graph
		std::size_t            m_frameCursor = 0;
	};

}
