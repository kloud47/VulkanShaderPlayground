#pragma once

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>

namespace vsp {
	class VulkanContext;
	class ImmediateSubmit;

	struct AllocatedBuffer {
		VkBuffer          buffer = VK_NULL_HANDLE;
		VmaAllocation     allocation = VK_NULL_HANDLE;
		VmaAllocationInfo info{};                       // info.pMappedData is set for CPU-visible buffers
		VkDeviceSize      size = 0;
	};

	// flags = 0                       -> fast GPU memory (VRAM), CPU cannot write it
	// flags = HOST_ACCESS_SEQUENTIAL_WRITE | MAPPED -> CPU-writable, permanently mapped (staging, per-frame data)
	AllocatedBuffer createBuffer(VmaAllocator allocator, VkDeviceSize size, 
								VkBufferUsageFlags usage, VmaAllocationCreateFlags flags = 0);

	void destroyBuffer(VmaAllocator allocator, AllocatedBuffer& buffer);

	// Create a buffer in VRAM and fill it with `data` through a temporary staging buffer.
	AllocatedBuffer createGpuBuffer(VulkanContext& ctx, ImmediateSubmit& immediate,
		const void* data, VkDeviceSize size, VkBufferUsageFlags usage);
}