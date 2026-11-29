#pragma once

#include <vulkan/vulkan.h>

#include <span>
#include <vector>

namespace vsp {

	class DescriptorLayoutBuilder {
	public:
		DescriptorLayoutBuilder& add(uint32_t binding, VkDescriptorType type, VkShaderStageFlags stages);
		VkDescriptorSetLayout build(VkDevice device) const;

	private:
		std::vector<VkDescriptorSetLayoutBinding> m_bindings;

	};
		
	namespace vkutil {

		VkDescriptorPool createDescriptorPool(VkDevice device, uint32_t maxSets, std::span<const VkDescriptorPoolSize> sizes);

		VkDescriptorSet allocateDescriptorSet(VkDevice device, VkDescriptorPool pool, VkDescriptorSetLayout layout);

		void writeUniformBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding,
			VkBuffer buffer, VkDeviceSize size);
	}
}