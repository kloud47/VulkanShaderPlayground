#include "vk/Buffer.h"
#include "vk/VulkanContext.h"
#include "vk/ImmediateSubmit.h"
#include "vk/VkCheck.h"

#include <cstring>


vsp::AllocatedBuffer vsp::createBuffer(VmaAllocator allocator, VkDeviceSize size, VkBufferUsageFlags usage, VmaAllocationCreateFlags flags)
{
	VkBufferCreateInfo bufferInfo{ VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
	bufferInfo.size = size;
	bufferInfo.usage = usage;
	bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

	VmaAllocationCreateInfo allocInfo{};
	allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
	allocInfo.flags = flags;

	AllocatedBuffer result;
	result.size = size;
	VK_CHECK(vmaCreateBuffer(allocator, &bufferInfo, &allocInfo, &result.buffer, &result.allocation, &result.info));

	return result;
}

void vsp::destroyBuffer(VmaAllocator allocator, AllocatedBuffer& buffer)
{
	if (buffer.buffer != VK_NULL_HANDLE)
		vmaDestroyBuffer(allocator, buffer.buffer, buffer.allocation);
	buffer = AllocatedBuffer{};
}

vsp::AllocatedBuffer vsp::createGpuBuffer(VulkanContext & ctx, ImmediateSubmit & immediate, const void* data, VkDeviceSize size, VkBufferUsageFlags usage)
{
	VmaAllocator allocator = ctx.allocator();

	// 1. Staging buffer: CPU-Visible, so we can memcpy into the staging buffer here:
	AllocatedBuffer stagingBuffer = createBuffer(allocator, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT); // => CPU can write in it:
	std::memcpy(stagingBuffer.info.pMappedData, data, static_cast<size_t>(size));

	// 2. The Real Buffer: VRAM memory and a valid copy destination:
	AllocatedBuffer gpuBuffer = createBuffer(allocator, size, usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT);

	// 3. Let the GPU copy staging to VRAM, and wait for it:
	immediate.submit([&](VkCommandBuffer cmd) {
		VkBufferCopy region{ 0, 0, size };   // srcOffset, dstOffset, size
		vkCmdCopyBuffer(cmd, stagingBuffer.buffer, gpuBuffer.buffer, 1, &region);

		// Make the copied bytes visible to everything that reads this buffer later
		// It makes sure that what the copy wrote is finished and actually visible before anything later tries to read the buffer
		VkBufferMemoryBarrier2 barrier{ VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2 };
		barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
		barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
		barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
		barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT;
		barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
		barrier.buffer = gpuBuffer.buffer;
		barrier.size = VK_WHOLE_SIZE;

		VkDependencyInfo dep{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
		dep.bufferMemoryBarrierCount = 1;
		dep.pBufferMemoryBarriers = &barrier;
		vkCmdPipelineBarrier2(cmd, &dep);
	});


	// 4. The staging buffer has done its job
	destroyBuffer(allocator, stagingBuffer);
	return gpuBuffer;
}
