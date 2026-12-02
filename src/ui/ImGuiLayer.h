#pragma once

#include <vulkan/vulkan.h>

namespace vsp {

	class VulkanContext;
	class Window;

	// Owns Dear ImGui: the library itself + its GLFW (input) and Vulkan (drawing) backends.
	//
	// Every frame:
	//   beginFrame()   -> start a new UI frame (ImGui::NewFrame)
	//   ImGui::...     -> build windows, sliders, buttons (anywhere in between)
	//   endFrame()     -> finish the UI frame (ImGui::Render): the UI is now a list of triangles
	//   render(cmd)    -> the renderer records those triangles into the frame's command buffer
	class ImGuiLayer {
	public:
		ImGuiLayer() = default;
		~ImGuiLayer();

		ImGuiLayer(const ImGuiLayer&) = delete;
		ImGuiLayer& operator=(const ImGuiLayer&) = delete;

		// colorFormat/depthFormat: the attachments of the rendering pass the UI is drawn into.
		// imageCount: how many swapchain images there are (ImGui keeps one vertex buffer per image).
		void init(VulkanContext& ctx, Window& window, VkFormat colorFormat, VkFormat depthFormat,
			uint32_t imageCount);
		void shutdown();

		void beginFrame();
		void endFrame();
		void render(VkCommandBuffer cmd);   // call between vkCmdBeginRendering and vkCmdEndRendering

		// True while the mouse is over (or dragging) a UI window: the camera should ignore it.
		bool wantsMouse() const;

	private:
		VulkanContext* m_ctx = nullptr;
	};

}
