#pragma once

#include <vulkan/vulkan.h>
#include <glm/glm.hpp>

namespace vsp {

	// Renderer options the UI can change while the app runs.
	struct RenderSettings {
		glm::vec3 clearColor{ 0.02f, 0.02f, 0.03f };   // LINEAR color: the sRGB swapchain encodes it
		bool      wireframe = false;                   // draw triangle edges only (a second pipeline)
		bool      vsync     = true;                    // FIFO (capped) vs IMMEDIATE/MAILBOX (uncapped)
	};

	// Read-only facts about the renderer, for the stats panel.
	struct RendererInfo {
		const char*      gpuName = "";
		VkExtent2D       extent{};
		uint32_t         imageCount = 0;
		VkPresentModeKHR presentMode{};
	};

}
