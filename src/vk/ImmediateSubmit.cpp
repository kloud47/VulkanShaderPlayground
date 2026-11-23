#include "ImmediateSubmit.h"
#include "VulkanContext.h"
#include "VkCheck.h"

void vsp::ImmediateSubmit::init(VulkanContext& ctx)
{
	m_ctx = &ctx;
	VkDevice device = ctx.device();

	VkCommandPoolCreateInfo commandPoolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
	commandPoolInfo.queueFamilyIndex = ctx.graphicsQueueFamily();
	VK_CHECK(vkCreateCommandPool(device, &commandPoolInfo, nullptr, &m_pool));

	VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
	allocInfo.commandPool	= m_pool;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandBufferCount = 1;
	VK_CHECK(vkAllocateCommandBuffers(device, &allocInfo, &m_cmd));

	VkFenceCreateInfo fenceCreateInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; // unsignaled: we reset+wait ourselves
	VK_CHECK(vkCreateFence(device, &fenceCreateInfo, nullptr, &m_fence));
}

void vsp::ImmediateSubmit::shutdown()
{	
	if (m_ctx == nullptr) return;
	VkDevice device = m_ctx->device();
	vkDestroyFence(device, m_fence, nullptr);
	vkDestroyCommandPool(device, m_pool, nullptr);   // frees m_cmd too
	m_fence = VK_NULL_HANDLE;
	m_pool = VK_NULL_HANDLE;
	m_cmd = VK_NULL_HANDLE;
	m_ctx = nullptr;
}

void vsp::ImmediateSubmit::submit(const std::function<void(VkCommandBuffer cmd)>&record)
{
	VkDevice device = m_ctx->device();

	VK_CHECK(vkResetFences(device, 1, &m_fence));
	VK_CHECK(vkResetCommandPool(device, m_pool, 0));

	VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	VK_CHECK(vkBeginCommandBuffer(m_cmd, &beginInfo));
	record(m_cmd);                                    // the caller writes its commands here
	VK_CHECK(vkEndCommandBuffer(m_cmd));

	VkCommandBufferSubmitInfo cmdInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
	cmdInfo.commandBuffer = m_cmd;

	VkSubmitInfo2 submitInfo{ VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
	submitInfo.commandBufferInfoCount = 1;
	submitInfo.pCommandBufferInfos = &cmdInfo;

	VK_CHECK(vkQueueSubmit2(m_ctx->graphicsQueue(), 1, &submitInfo, m_fence));
	VK_CHECK(vkWaitForFences(device, 1, &m_fence, VK_TRUE, UINT64_MAX));   // block until done
}
