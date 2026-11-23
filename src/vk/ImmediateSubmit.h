#pragma once

#include <vulkan/vulkan.h>

#include <functional>

namespace vsp {
	
	class VulkanContext;

	// Record a few commands, submit them, and WAIT until the GPU has finished.
	// For one-off work outside the frame loop: uploading meshes now, textures in Phase 6.
	// Never use it per frame: the CPU stalls until the GPU is done.
	class ImmediateSubmit {
	public:
		void init(VulkanContext& ctx);
		void shutdown();

		void submit(const std::function<void(VkCommandBuffer cmd)>& record);

	private:
		VulkanContext* m_ctx = nullptr;
		VkCommandPool   m_pool = VK_NULL_HANDLE;
		VkCommandBuffer m_cmd = VK_NULL_HANDLE;
		VkFence         m_fence = VK_NULL_HANDLE;

	};
}