#include "ui/PlaygroundUI.h"

#include "scene/Camera.h"

#include <imgui.h>
#include <glm/gtc/type_ptr.hpp>              // glm::value_ptr: a glm::vec3 as a float[3] for ImGui
#include <algorithm>

namespace {

	// VK_PRESENT_MODE_FIFO_KHR -> "FIFO (vsync)": short names for the stats line
	const char* presentModeName(VkPresentModeKHR mode)
	{
		switch (mode) {
		case VK_PRESENT_MODE_FIFO_KHR:      return "FIFO (vsync)";
		case VK_PRESENT_MODE_MAILBOX_KHR:   return "MAILBOX";
		case VK_PRESENT_MODE_IMMEDIATE_KHR: return "IMMEDIATE";
		default:                            return "other";
		}
	}

}

void vsp::PlaygroundUI::draw(PlaygroundState& state, OrbitCamera& camera, const RendererInfo& info,
                             float dtSeconds)
{
	// First run only: put the window in the top-left corner. After that ImGui remembers where
	// you dragged it (in imgui.ini, next to the exe).
	ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
	// Width in "font sizes", so it fits on a 100% or a 150% display alike
	ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 22.0f, 0.0f), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Playground")) {     // false when the window is collapsed: skip its contents
		statsSection(info, dtSeconds);
		objectSection(state);
		cameraSection(camera);
		renderingSection(state);
	}
	ImGui::End();                         // always call End(), even if Begin() returned false

	if (state.showDemo)
		ImGui::ShowDemoWindow(&state.showDemo);   // its close button sets showDemo back to false
}

void vsp::PlaygroundUI::statsSection(const RendererInfo& info, float dtSeconds)
{
	// Record this frame's time in a ring buffer (the oldest value gets overwritten)
	m_frameMs[m_frameCursor] = dtSeconds * 1000.0f;
	m_frameCursor = (m_frameCursor + 1) % m_frameMs.size();

	if (!ImGui::CollapsingHeader("Stats", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	const ImGuiIO& io = ImGui::GetIO();   // io.Framerate: ImGui's own smoothed FPS
	ImGui::Text("%.0f FPS  (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);

	const float maxMs = *std::max_element(m_frameMs.begin(), m_frameMs.end());
	ImGui::PlotLines("##frametimes", m_frameMs.data(), static_cast<int>(m_frameMs.size()),
		static_cast<int>(m_frameCursor), "frame time (ms)", 0.0f, std::max(maxMs, 1.0f) * 1.2f,
		ImVec2(-1.0f, 50.0f));            // -1 = full width

	ImGui::TextDisabled("%s", info.gpuName);
	ImGui::TextDisabled("%u x %u, %u images, %s", info.extent.width, info.extent.height,
		info.imageCount, presentModeName(info.presentMode));
}

void vsp::PlaygroundUI::objectSection(PlaygroundState& state)
{
	if (!ImGui::CollapsingHeader("Object", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	Transform& t = state.object;
	// Drag widgets: click-drag left/right to change, double-click (or Ctrl+click) to type a value
	ImGui::DragFloat3("Position", glm::value_ptr(t.position), 0.01f);
	ImGui::DragFloat3("Rotation", glm::value_ptr(t.rotationDeg), 1.0f, -360.0f, 360.0f, "%.0f deg");
	ImGui::DragFloat3("Scale", glm::value_ptr(t.scale), 0.01f, 0.01f, 10.0f);

	ImGui::Checkbox("Auto spin", &state.autoSpin);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(-1.0f);
	ImGui::SliderFloat("##spin", &state.spinSpeed, -180.0f, 180.0f, "%.0f deg/s");

	if (ImGui::Button("Reset object"))
		t = Transform{};
}

void vsp::PlaygroundUI::cameraSection(OrbitCamera& camera)
{
	if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	// SliderAngle edits RADIANS but shows DEGREES: exactly how OrbitCamera stores its angles
	ImGui::SliderAngle("Yaw", &camera.yaw, -180.0f, 180.0f);
	ImGui::SliderAngle("Pitch", &camera.pitch, -89.0f, 89.0f);
	ImGui::SliderFloat("Distance", &camera.distance, 0.2f, 100.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
	ImGui::SliderAngle("FOV", &camera.fovY, 20.0f, 120.0f);
	ImGui::DragFloat3("Target", glm::value_ptr(camera.target), 0.01f);

	if (ImGui::Button("Reset camera"))
		camera.reset();
	ImGui::SameLine();
	ImGui::TextDisabled("(?)");
	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("In the 3D view: left-drag orbits, right-drag pans, the wheel zooms");
}

void vsp::PlaygroundUI::renderingSection(PlaygroundState& state)
{
	if (!ImGui::CollapsingHeader("Rendering", ImGuiTreeNodeFlags_DefaultOpen))
		return;

	RenderSettings& r = state.render;
	// Float: show the real LINEAR values (0..1), not 0..255
	ImGui::ColorEdit3("Clear color", glm::value_ptr(r.clearColor), ImGuiColorEditFlags_Float);
	ImGui::Checkbox("Wireframe", &r.wireframe);
	ImGui::SameLine();
	ImGui::Checkbox("VSync", &r.vsync);
	ImGui::SameLine();
	ImGui::Checkbox("ImGui demo", &state.showDemo);
}
