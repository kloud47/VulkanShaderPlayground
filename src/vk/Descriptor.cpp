#include "Descriptor.h"
#include "vk/VkCheck.h"

vsp::DescriptorLayoutBuilder& vsp::DescriptorLayoutBuilder::add(uint32_t binding, VkDescriptorType type, VkShaderStageFlags stages)
{
	VkDescriptorSetLayoutBinding b{};
	b.binding = binding;
	b.descriptorType = type;
	b.descriptorCount = 1;
	b.stageFlags = stages;
	m_bindings.push_back(b);
	return *this;
}

VkDescriptorSetLayout vsp::DescriptorLayoutBuilder::build(VkDevice device) const
{
	VkDescriptorSetLayoutCreateInfo info{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
	info.bindingCount = static_cast<uint32_t>(m_bindings.size());
	info.pBindings = m_bindings.data();

	VkDescriptorSetLayout layout = VK_NULL_HANDLE;
	VK_CHECK(vkCreateDescriptorSetLayout(device, &info, nullptr, &layout));
	return layout;
}

VkDescriptorPool vsp::vkutil::createDescriptorPool(VkDevice device, uint32_t maxSets, std::span<const VkDescriptorPoolSize> sizes)
{
	VkDescriptorPoolCreateInfo info{ VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
	info.maxSets = maxSets;
	info.poolSizeCount = static_cast<uint32_t>(sizes.size());
	info.pPoolSizes = sizes.data();

	VkDescriptorPool pool = VK_NULL_HANDLE;
	VK_CHECK(vkCreateDescriptorPool(device, &info, nullptr, &pool));
	return pool;
}

VkDescriptorSet vsp::vkutil::allocateDescriptorSet(VkDevice device, VkDescriptorPool pool, VkDescriptorSetLayout layout)
{
	VkDescriptorSetAllocateInfo info{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
	info.descriptorPool = pool;
	info.descriptorSetCount = 1;
	info.pSetLayouts = &layout;

	VkDescriptorSet set = VK_NULL_HANDLE;
	VK_CHECK(vkAllocateDescriptorSets(device, &info, &set));
	return set;
}

// Point `binding` of `set` at a uniform buffer.
void vsp::vkutil::writeUniformBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, VkBuffer buffer, VkDeviceSize size)
{
	VkDescriptorBufferInfo bufferInfo{};
	bufferInfo.buffer = buffer;
	bufferInfo.offset = 0;
	bufferInfo.range = size;

	VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
	write.dstSet = set;
	write.dstBinding = binding;
	write.descriptorCount = 1;
	write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	write.pBufferInfo = &bufferInfo;

	vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
}
