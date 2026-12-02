#include "ui/ImGuiLayer.h"

#include "vk/VulkanContext.h"
#include "vk/VkCheck.h"
#include "core/Window.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>

#include <cassert>
#include <cmath>

namespace {

	// ImGui calls this after every Vulkan call it makes; reuse our VK_CHECK behaviour
	void checkVk(VkResult result) { VK_CHECK(result); }

	// sRGB-encoded value (0..1) -> linear value. See "the sRGB gotcha" in lesson 4.1.
	float srgbToLinear(float c)
	{
		return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
	}

}

vsp::ImGuiLayer::~ImGuiLayer()
{
	assert(m_ctx == nullptr && "ImGuiLayer::shutdown() not called");
}

void vsp::ImGuiLayer::init(VulkanContext& ctx, Window& window, VkFormat colorFormat, VkFormat depthFormat,
	uint32_t imageCount)
{
	m_ctx = &ctx;

	// ---- 1. The core library: one "context" holds all UI state -----------------------------
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;   // Tab / arrows move between widgets

	ImGui::StyleColorsDark();

	// The sRGB gotcha: ImGui's colors are written for a NORMAL (UNORM) window. Our swapchain is
	// *_SRGB, so the GPU "encodes" every color we write, and ImGui's colors would get brighter and
	// washed out. Decode them once here, so the GPU's encode brings them back to what ImGui meant.
	ImGuiStyle& style = ImGui::GetStyle();
	for (ImVec4& c : style.Colors) {
		c.x = srgbToLinear(c.x);
		c.y = srgbToLinear(c.y);
		c.z = srgbToLinear(c.z);
	}

	// High-DPI laptops (125%, 150%): make the UI as big as Windows makes everything else
	const float dpiScale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());
	style.ScaleAllSizes(dpiScale);
	style.FontScaleDpi = dpiScale;

	// ---- 2. Platform backend: mouse, keyboard, cursor, window size from GLFW ---------------
	// install_callbacks = true: ImGui adds its own GLFW callbacks and CHAINS to the ones Window
	// already installed (scroll, resize, Esc), so ours keep working.
	ImGui_ImplGlfw_InitForVulkan(window.handle(), true);

	// ---- 3. Renderer backend: draws ImGui's triangles with Vulkan --------------------------
	ImGui_ImplVulkan_InitInfo info{};
	info.ApiVersion = VK_API_VERSION_1_3;      // -> uses core vkCmdBeginRendering, no KHR
	info.Instance = ctx.instance();
	info.PhysicalDevice = ctx.physicalDevice();
	info.Device = ctx.device();
	info.QueueFamily = ctx.graphicsQueueFamily();
	info.Queue = ctx.graphicsQueue();
	info.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;   // ImGui makes its own pool
	info.MinImageCount = 2;
	info.ImageCount = imageCount;
	info.CheckVkResultFn = checkVk;

	// Dynamic rendering: instead of a VkRenderPass, tell ImGui the FORMATS of the attachments it
	// will draw into. They must match our vkCmdBeginRendering exactly: color + depth.
	info.UseDynamicRendering = true;
	VkPipelineRenderingCreateInfo& rendering = info.PipelineInfoMain.PipelineRenderingCreateInfo;
	rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	rendering.colorAttachmentCount = 1;
	rendering.pColorAttachmentFormats = &colorFormat;   // only read during Init: a local is fine
	rendering.depthAttachmentFormat = depthFormat;

	ImGui_ImplVulkan_Init(&info);
	// (No font upload step: since ImGui 1.92 the backend uploads the font texture by itself
	//  the first time it draws.)
}

void vsp::ImGuiLayer::shutdown()
{
	if (m_ctx == nullptr) return;

	vkDeviceWaitIdle(m_ctx->device());   // ImGui's buffers may still be in use by the GPU
	ImGui_ImplVulkan_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	m_ctx = nullptr;
}

void vsp::ImGuiLayer::beginFrame()
{
	ImGui_ImplVulkan_NewFrame();
	ImGui_ImplGlfw_NewFrame();    // reads mouse/keyboard, window size, delta time
	ImGui::NewFrame();
}

void vsp::ImGuiLayer::endFrame()
{
	ImGui::Render();              // turns all windows into vertex/index lists (ImDrawData)
}

void vsp::ImGuiLayer::render(VkCommandBuffer cmd)
{
	ImDrawData* drawData = ImGui::GetDrawData();
	if (drawData != nullptr)
		ImGui_ImplVulkan_RenderDrawData(drawData, cmd);
}

bool vsp::ImGuiLayer::wantsMouse() const
{
	return ImGui::GetIO().WantCaptureMouse;
}
