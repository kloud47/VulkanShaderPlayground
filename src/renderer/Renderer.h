#pragma once

#include "vk/SwapChain.h"

#include <vulkan/vulkan.h>

#include "vk/Buffer.h"
#include "vk/ImmediateSubmit.h"
#include "vk/Image.h"
#include "renderer/RenderSettings.h"

#include <array>
#include <cassert>
#include <cstdint>

namespace vsp {

	class VulkanContext;
	class Window;
	class OrbitCamera;
	class ImGuiLayer;
	struct Transform;

	constexpr uint32_t kMaxFramesInFlight = 2;
	constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;

	// Everything the CPU touches per frame needs one copy per frame in flight.
	struct FrameData {
		VkCommandPool   commandPool = VK_NULL_HANDLE;
		VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
		VkSemaphore     imageAvailable = VK_NULL_HANDLE;   // acquire -> render  (GPU waits)
		VkFence         inFlight = VK_NULL_HANDLE;   // GPU done -> CPU    (CPU waits)
		AllocatedBuffer frameUBO;
		VkDescriptorSet frameSet = VK_NULL_HANDLE;
	};

	class Renderer {
	public:
		Renderer() = default;
		~Renderer() { assert(m_ctx == nullptr && "Renderer::shutdown() not called"); }

		Renderer(const Renderer&) = delete;
		Renderer& operator=(const Renderer&) = delete;

		void init(VulkanContext& ctx, Window& window);
		void shutdown();
		void drawFrame(double timeSeconds, const OrbitCamera& camera, const Transform& object,
			const RenderSettings& settings, ImGuiLayer& ui);

		RendererInfo info() const;                                          // for the stats panel (4.2)

		VkFormat colorFormat() const { return m_swapchain.format(); }       // for ImGui (4.1)
		uint32_t imageCount()  const { return m_swapchain.imageCount(); }

	private:
		void createFrames();
		void destroyFrames();
		void recreateSwapchain();

		void recordCommands(VkCommandBuffer cmd, uint32_t imageIndex, VkDescriptorSet frameSet,
			const Transform& object, const RenderSettings& settings, ImGuiLayer& ui);
		void updateFrameUBO(FrameData& frame, double timeSeconds, const OrbitCamera& camera);
		void createDescriptors();
		void destroyDescriptors();


		void createPipelines();
		void destroyPipelines();

		void createQuad();
		void destroyQuad();

		void createDepth();
		void destroyDepth();
		void createCube();
		void destroyCube();


		VulkanContext*			m_ctx		= nullptr;
		Window*					m_window	= nullptr;
		Swapchain				m_swapchain;
		AllocatedImage			m_depthImage;

		std::array<FrameData, kMaxFramesInFlight> m_frames{};
		uint32_t				m_frameIndex = 0;
		bool					m_vsync = true;
		VkDescriptorSetLayout   m_frameSetLayout = VK_NULL_HANDLE;
		VkDescriptorPool        m_descriptorPool = VK_NULL_HANDLE;
		double					m_lastTime = 0.0f;
		VkPipelineLayout		m_pipelineLayout = VK_NULL_HANDLE;   // what resources shaders get (nothing yet)
		VkPipeline				m_meshPipeline = VK_NULL_HANDLE;
		VkPipeline				m_wireframePipeline = VK_NULL_HANDLE;   // same shaders, edges only (4.2)

		ImmediateSubmit			m_immediate;
		AllocatedBuffer			m_vertexBuffer;
		AllocatedBuffer			m_indexBuffer;
		uint32_t				m_indexCount = 0;

		// -------------------------------------------------------------------------------------------------------------
		uint64_t				m_frameNumber = 0;   // DEBUG: total frames drawn
		uint64_t				m_logUntil = 12;  // DEBUG: log frames while m_frameNumber < this
	};

}