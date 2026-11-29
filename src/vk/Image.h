#pragma once

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>

namespace vsp {

	struct AllocatedImage {
		VkImage			image = VK_NULL_HANDLE;
		VkImageView     view = VK_NULL_HANDLE;
		VmaAllocation   allocation = VK_NULL_HANDLE;
		VkFormat		format = VK_FORMAT_UNDEFINED;
		VkExtent2D		extent{};
	};

	AllocatedImage createImage(VmaAllocator allocator, VkDevice device, VkExtent2D extent, VkFormat format,
		VkImageUsageFlags usage, VkImageAspectFlags aspect);

	void destroyImage(VmaAllocator allocator, VkDevice device, AllocatedImage& image);
}