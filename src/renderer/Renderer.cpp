#include "renderer/Renderer.h"

#include "vk/VulkanContext.h"
#include "vk/VkCheck.h"
#include "vk/VkUtils.h"
#include "vk/ShaderModule.h"
#include "vk/PipelineBuilder.h"
#include "vk/Descriptor.h"
#include "core/Window.h"
#include "core/log.h"

#include "renderer/Vertex.h"
#include "renderer/ShaderTypes.h"
#include "scene/Camera.h"
#include "ui/ImGuiLayer.h"
#include "scene/Transform.h"

#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>		// glm::rotate, glm::lookAt, glm::perspective


namespace {
	// Must match the push_constant block in the shaders, byte for byte
	struct PushConstants {
		glm::mat4 mvp;    // bytes 0-63:  projection * view * model
		float     time;   // bytes 64-67: seconds since start
	};
	static_assert(sizeof(PushConstants) == 68, "PushConstants must match the GLSL block"); // Runs at compile time for the Check:
}


void vsp::Renderer::init(VulkanContext& ctx, Window& window)
{
	m_ctx = &ctx;
	m_window = &window;

	const auto fb = window.framebufferExtent();
	m_swapchain.init(ctx, { fb.width, fb.height }, m_vsync);
	createDepth();
	createFrames();
	m_immediate.init(ctx);
	createDescriptors();
	createPipelines();
	createCube();
}

void vsp::Renderer::shutdown()
{
	if (m_ctx == nullptr) return;

	vkDeviceWaitIdle(m_ctx->device());   // never destroy things the GPU is still using
	destroyCube();
	destroyPipelines();
	destroyDescriptors();
	m_immediate.shutdown();
	destroyFrames();
	destroyDepth();
	m_swapchain.shutdown();
	m_ctx = nullptr;
}

void vsp::Renderer::createFrames()
{
	VkDevice device = m_ctx->device();

	for (FrameData& data : m_frames)
	{
		VkCommandPoolCreateInfo poolInfo{ VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
		poolInfo.queueFamilyIndex = m_ctx->graphicsQueueFamily();
		VK_CHECK(vkCreateCommandPool(device, &poolInfo, nullptr, &data.commandPool));

		VkCommandBufferAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
		allocInfo.commandPool = data.commandPool;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount = 1;
		VK_CHECK(vkAllocateCommandBuffers(device, &allocInfo, &data.commandBuffer));

		VkSemaphoreCreateInfo semInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		VK_CHECK(vkCreateSemaphore(device, &semInfo, nullptr, &data.imageAvailable));

		VkFenceCreateInfo fenceInfo{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;   // so the very first wait doesn't block forever
		VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &data.inFlight));
	}
}

void vsp::Renderer::destroyFrames()
{
	VkDevice device = m_ctx->device();

	for (FrameData& f : m_frames) {
		vkDestroyFence(device, f.inFlight, nullptr);
		vkDestroySemaphore(device, f.imageAvailable, nullptr);
		vkDestroyCommandPool(device, f.commandPool, nullptr);   // also frees its command buffer
		f = FrameData{};
	}
}

void vsp::Renderer::recreateSwapchain()
{
	while (m_window->isMinimized())   // a 0x0 swapchain is invalid: sleep until restored
		m_window->waitEvents();

	const auto fb = m_window->framebufferExtent();
	m_swapchain.recreate({ fb.width, fb.height }, m_vsync);   // waits idle internally

	destroyDepth();
	createDepth();

	m_logUntil = m_frameNumber + 8;   // DEBUG: log the next 8 frames after a recreate
}

void vsp::Renderer::createDescriptors()
{
	VkDevice device = m_ctx->device();

	// 1. The LAYOUT of set 0: one uniform buffer at binding 0, readable by both shader stages
	m_frameSetLayout = DescriptorLayoutBuilder{}
		.add(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
		.build(device);

	// 2. A POOL big enough for one set per frame in flight
	const VkDescriptorPoolSize sizes[] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, kMaxFramesInFlight } };
	m_descriptorPool = vkutil::createDescriptorPool(device, kMaxFramesInFlight, sizes);

	// 3. Per frame in flight: a CPU-writable uniform buffer + a set that points at it
	for (FrameData& f : m_frames) {
		f.frameUBO = createBuffer(m_ctx->allocator(), sizeof(FrameUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
			VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT);
		f.frameSet = vkutil::allocateDescriptorSet(device, m_descriptorPool, m_frameSetLayout);
		vkutil::writeUniformBuffer(device, f.frameSet, 0, f.frameUBO.buffer, sizeof(FrameUBO));
	}

}

void vsp::Renderer::destroyDescriptors()
{
	VkDevice device = m_ctx->device();
	for (FrameData& f : m_frames) {
		destroyBuffer(m_ctx->allocator(), f.frameUBO);
		f.frameSet = VK_NULL_HANDLE;                              // freed together with the pool
	}
	vkDestroyDescriptorPool(device, m_descriptorPool, nullptr);
	vkDestroyDescriptorSetLayout(device, m_frameSetLayout, nullptr);
	m_descriptorPool = VK_NULL_HANDLE;
	m_frameSetLayout = VK_NULL_HANDLE;
}

void vsp::Renderer::updateFrameUBO(FrameData& frame, double timeSeconds, const OrbitCamera& camera)
{
	const VkExtent2D extent = m_swapchain.extent();
	const float aspect = static_cast<float>(extent.width) / static_cast<float>(extent.height);
	const float time = static_cast<float>(timeSeconds);

	// A fixed camera for now (the orbit camera arrives in 3.4)
	const glm::vec3 eye(0.0f, 0.0f, 2.5f);

	FrameUBO ubo{};
	ubo.view = camera.view();
	ubo.proj = camera.projection(aspect);                    // already Y-flipped for Vulkan
	//ubo.proj[1][1] *= -1.0f;                                       // Vulkan clip-space Y points down
	ubo.viewProj = ubo.proj * ubo.view;
	ubo.cameraPos = glm::vec4(camera.position(), 1.0f);
	ubo.resolution = glm::vec2(static_cast<float>(extent.width), static_cast<float>(extent.height));
	ubo.time = time;
	ubo.deltaTime = static_cast<float>(timeSeconds - m_lastTime);
	m_lastTime = timeSeconds;

	// The buffer is persistently mapped: just copy. Flush in case the memory isn't HOST_COHERENT
	// (VMA makes this a no-op when it is).
	std::memcpy(frame.frameUBO.info.pMappedData, &ubo, sizeof(ubo));
	VK_CHECK(vmaFlushAllocation(m_ctx->allocator(), frame.frameUBO.allocation, 0, VK_WHOLE_SIZE));
}

// ======================================================================== the frame


void vsp::Renderer::drawFrame(double timeSeconds, const OrbitCamera& camera, const Transform& object,
	const RenderSettings& settings, ImGuiLayer& ui)
{
	if (m_window->isMinimized()) {    // nothing to draw into; sleep instead of spinning
		m_window->waitEvents();
		return;
	}

	// VSync is a property of the SWAPCHAIN (its present mode), so changing it means rebuilding it
	if (settings.vsync != m_vsync) {
		m_vsync = settings.vsync;
		recreateSwapchain();
	}

	VkDevice   device = m_ctx->device();
	FrameData& frame = m_frames[m_frameIndex];

	// 1. Wait until the GPU has finished the last frame that used this slot
	VK_CHECK(vkWaitForFences(device, 1, &frame.inFlight, VK_TRUE, UINT64_MAX));

	uint32_t imageIndex = 0;
	const VkResult acquire = vkAcquireNextImageKHR(device, m_swapchain.handle(), UINT64_MAX, frame.imageAvailable, VK_NULL_HANDLE, &imageIndex);

	if (acquire == VK_ERROR_OUT_OF_DATE_KHR) {		// window changed: rebuild, skip this frame
		recreateSwapchain();
		return;
	}
	if (acquire != VK_SUBOPTIMAL_KHR)				// SUBOPTIMAL: still usable, carry on
		VK_CHECK(acquire);

	if (m_frameNumber < m_logUntil)
	{
		log::info(" frame #{:<3} | frame slot (m_frameIndex) = {} | swapchain image (imageIndex) = {} ", m_frameNumber, m_frameIndex, imageIndex);
	}

	// 3. Only now that we will definitely submit: reset fence and command pool
	VK_CHECK(vkResetFences(device, 1, &frame.inFlight));
	VK_CHECK(vkResetCommandPool(device, frame.commandPool, 0));

	// 3b. The GPU is done with this slot (fence), so its FrameUBO can be overwritten now
	updateFrameUBO(frame, timeSeconds, camera);


	// 4. Record this frame's commands
	recordCommands(frame.commandBuffer, imageIndex, frame.frameSet, object, settings, ui);

	// 5. Submit: wait for the image to be free, signal when rendering is done
	VkSemaphoreSubmitInfo waitInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO };
	waitInfo.semaphore = frame.imageAvailable;
	waitInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

	VkSemaphoreSubmitInfo signalInfo{ VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO };
	signalInfo.semaphore = m_swapchain.renderFinished(imageIndex);
	signalInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;

//	acquire                 GPU work(your notepad)                 present
//		─────────►[WAIT]  ───────────────────────────────►[SIGNAL]  ─────────►
//		imageAvailable                             renderFinished
//		"is the board free yet?"                   "I'm done painting"
	VkCommandBufferSubmitInfo cmdInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
	cmdInfo.commandBuffer = frame.commandBuffer;
	
	VkSubmitInfo2 submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
	submit.waitSemaphoreInfoCount = 1;
	submit.pWaitSemaphoreInfos = &waitInfo;
	submit.commandBufferInfoCount = 1;
	submit.pCommandBufferInfos = &cmdInfo;
	submit.signalSemaphoreInfoCount = 1;
	submit.pSignalSemaphoreInfos = &signalInfo;

	VK_CHECK(vkQueueSubmit2(m_ctx->graphicsQueue(), 1, &submit, frame.inFlight));
	
	// 6. Present: hand the image back once rendering has finished
	VkSemaphore renderFinished = m_swapchain.renderFinished(imageIndex);
	VkSwapchainKHR swapchian = m_swapchain.handle();


	VkPresentInfoKHR  presentInfo{ VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &renderFinished;
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = &swapchian;
	presentInfo.pImageIndices = &imageIndex;

	const VkResult present = vkQueuePresentKHR(m_ctx->graphicsQueue(), &presentInfo);

	// 7. Window changed? Rebuild the swapchain now (after presenting, never mid-frame)
	const bool resized = m_window->consumeResizedFlag();
	if (present == VK_ERROR_OUT_OF_DATE_KHR || present == VK_SUBOPTIMAL_KHR || resized)
		recreateSwapchain();
	else
		VK_CHECK(present);

	// 8. Next slot
	m_frameIndex = (m_frameIndex + 1) % kMaxFramesInFlight;
	++m_frameNumber;
}

void vsp::Renderer::recordCommands(VkCommandBuffer cmd, uint32_t imageIndex, VkDescriptorSet frameSet,
	const Transform& object, const RenderSettings& settings, ImGuiLayer& ui)
{
	VkCommandBufferBeginInfo beginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;   // re-recorded every frame
	VK_CHECK(vkBeginCommandBuffer(cmd, &beginInfo));

	const VkImage image = m_swapchain.image(imageIndex);

	// Barrier 1: "whatever was in it" -> ready to be drawn into
	vkutil::transitionImage(cmd, image,
		VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);

	// Depth image transition
	vkutil::transitionImage(cmd, m_depthImage.image,
		VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
		VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_IMAGE_ASPECT_DEPTH_BIT);

	// Dynamic rendering: the image view goes straight in. No VkRenderPass, no VkFramebuffer.
	VkRenderingAttachmentInfo color{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
	color.imageView = m_swapchain.view(imageIndex);
	color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	color.clearValue.color = { { settings.clearColor.r, settings.clearColor.g, settings.clearColor.b, 1.0f } };

	VkRenderingAttachmentInfo depth{ VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
	depth.imageView = m_depthImage.view;
	depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	depth.clearValue.depthStencil = { 1.0f, 0 };

	VkRenderingInfo renderingInfo{ VK_STRUCTURE_TYPE_RENDERING_INFO };
	renderingInfo.renderArea = { { 0, 0 }, m_swapchain.extent() };
	renderingInfo.layerCount = 1;
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &color;
	renderingInfo.pDepthAttachment = &depth;

	vkCmdBeginRendering(cmd, &renderingInfo); //----------------------------------------------------------------------------------------

	// Which pipeline (shaders + fixed settings) to draw with: filled or wireframe
	vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
		settings.wireframe ? m_wireframePipeline : m_meshPipeline);

	// Dynamic state: cover the whole swapchain image (changes on resize, so set every frame)
	const VkExtent2D extent = m_swapchain.extent();
	VkViewport viewport{};
	viewport.width = static_cast<float>(extent.width);
	viewport.height = static_cast<float>(extent.height);
	viewport.maxDepth = 1.0f;
	vkCmdSetViewport(cmd, 0, 1, &viewport);

	VkRect2D scissor{ { 0, 0 }, extent };
	vkCmdSetScissor(cmd, 0, 1, &scissor);

	//////////////////////////////////////////////////////////////////////////////////////////
	// Where the vertices and indices come from
	VkDeviceSize offset = 0;
	vkCmdBindVertexBuffers(cmd, 0, 1, &m_vertexBuffer.buffer, &offset);   // binding 0
	vkCmdBindIndexBuffer(cmd, m_indexBuffer.buffer, 0, VK_INDEX_TYPE_UINT32);

	///////////////( Model, View, Projection )///////////////////////////////////////////////////////////////////////////
		// ---- per-frame data comes from the FrameUBO (set 0), per-draw data from a push constant
	vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout,
		0, 1, &frameSet,      // first set = 0, one set
		0, nullptr);          // no dynamic offsets

	// MODEL: object -> world, from the Transform the UI edits
	MeshPushConstants push{};
	push.model = object.matrix();

	vkCmdPushConstants(cmd, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(MeshPushConstants), &push);


	// 6 indices = 2 triangles, built from only 4 vertices
	vkCmdDrawIndexed(cmd, m_indexCount, 1, 0, 0, 0);

	// The UI last, so it's drawn on top of the scene (same rendering pass, its own pipeline)
	ui.render(cmd);


	vkCmdEndRendering(cmd);  //----------------------------------------------------------------------------------------

	// Barrier 2: drawn -> ready to be shown
	vkutil::transitionImage(cmd, image,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE);

	VK_CHECK(vkEndCommandBuffer(cmd));
}

void vsp::Renderer::createPipelines()
{
	VkDevice device = m_ctx->device();


	VkPushConstantRange pushRange{};
	pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
	pushRange.offset = 0;
	pushRange.size = sizeof(MeshPushConstants);

	// Pipeline layout = the list of resources the shaders can access. Empty for now:
	// push constants and descriptor 
	VkPipelineLayoutCreateInfo pipelineLayoutInfo{ VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
	pipelineLayoutInfo.setLayoutCount = 1;                 // set 0 = the FrameUBO
	pipelineLayoutInfo.pSetLayouts = &m_frameSetLayout;
	pipelineLayoutInfo.pushConstantRangeCount = 1;
	pipelineLayoutInfo.pPushConstantRanges = &pushRange;
	VK_CHECK(vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &m_pipelineLayout));

	VkShaderModule vert = vkutil::loadShaderModule(device, vkutil::shaderPath("beatPulse.vert"));
	VkShaderModule frag = vkutil::loadShaderModule(device, vkutil::shaderPath("beatPulse.frag"));

	const VkVertexInputBindingDescription binding = vertexBinding();
	const auto                            attributes = vertexAttributes();

	// a Builder pattern with a fluent interface (method chaining), used on a temporary object.
	m_meshPipeline = PipelineBuilder{}
		.shaders(vert, frag)
		.colorFormat(m_swapchain.format())
		.vertexInput({ &binding, 1 }, attributes)
		.depthFormat(kDepthFormat)
		.depthTest(true, true, VK_COMPARE_OP_LESS)
		.cullMode(VK_CULL_MODE_BACK_BIT, VK_FRONT_FACE_COUNTER_CLOCKWISE)	// skip faces pointing away
		.build(device, m_pipelineLayout);

	// Wireframe: the same pipeline, but rasterize only the triangle EDGES (needs the
	// fillModeNonSolid device feature, enabled in 1.2) and show back faces too
	m_wireframePipeline = PipelineBuilder{}
		.shaders(vert, frag)
		.colorFormat(m_swapchain.format())
		.vertexInput({ &binding, 1 }, attributes)
		.depthFormat(kDepthFormat)
		.depthTest(true, true, VK_COMPARE_OP_LESS)
		.polygonMode(VK_POLYGON_MODE_LINE)
		.cullMode(VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE)
		.build(device, m_pipelineLayout);

	// The pipelines have their own compiled copy of the code: the modules can go now
	vkDestroyShaderModule(device, frag, nullptr);
	vkDestroyShaderModule(device, vert, nullptr);
}

void vsp::Renderer::destroyPipelines()
{
	VkDevice device = m_ctx->device();
	vkDestroyPipeline(device, m_wireframePipeline, nullptr);
	vkDestroyPipeline(device, m_meshPipeline, nullptr);
	m_wireframePipeline = VK_NULL_HANDLE;
	vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
	m_meshPipeline = VK_NULL_HANDLE;
	m_pipelineLayout = VK_NULL_HANDLE;
}

void vsp::Renderer::createCube()
{
	// 6 faces x 4 corners = 24 vertices. Corners are NOT shared between faces, because each face
	// needs its own normal and UVs (a corner touches 3 faces pointing 3 different ways).
	//
	// Each face is described by 3 directions:  n = outward normal,  r = "right" (+u),  up = "up" (-v)
	// r x up = n, so the face is seen correctly from OUTSIDE.
	struct Face { glm::vec3 n, r, up; };
	const Face faces[6] = {
		{ { 1, 0, 0 },{ 0, 0,-1 },{ 0, 1, 0 } },   // +X right
		{ { -1, 0, 0 },{ 0, 0, 1 },{ 0, 1, 0 } },   // -X left
		{ { 0, 1, 0 },{ 1, 0, 0 },{ 0, 0,-1 } },   // +Y top
		{ { 0,-1, 0 },{ 1, 0, 0 },{ 0, 0, 1 } },   // -Y bottom
		{ { 0, 0, 1 },{ 1, 0, 0 },{ 0, 1, 0 } },   // +Z front
		{ { 0, 0,-1 },{ -1, 0, 0 },{ 0, 1, 0 } },   // -Z back
	};

	std::vector<Vertex>   vertices;
	std::vector<uint32_t> indices;
	for (const Face& f : faces) {
		const uint32_t base = static_cast<uint32_t>(vertices.size());
		const glm::vec4 tangent(f.r, 1.0f);
		//                     position (cube from -0.5 to 0.5)        normal  uv
		vertices.push_back({ 0.5f * (f.n - f.r + f.up), f.n,{ 0, 0 }, tangent });   // top-left
		vertices.push_back({ 0.5f * (f.n + f.r + f.up), f.n,{ 1, 0 }, tangent });   // top-right
		vertices.push_back({ 0.5f * (f.n + f.r - f.up), f.n,{ 1, 1 }, tangent });   // bottom-right
		vertices.push_back({ 0.5f * (f.n - f.r - f.up), f.n,{ 0, 1 }, tangent });   // bottom-left

		// Counter-clockwise when seen from outside: TL -> BL -> BR, then BR -> TR -> TL
		const uint32_t faceIndices[6] = { 0, 3, 2,   2, 1, 0 };
		for (uint32_t i : faceIndices)
			indices.push_back(base + i);
	}

	m_vertexBuffer = createGpuBuffer(*m_ctx, m_immediate, vertices.data(), vertices.size() * sizeof(Vertex),
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
	m_indexBuffer = createGpuBuffer(*m_ctx, m_immediate, indices.data(), indices.size() * sizeof(uint32_t),
		VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
	m_indexCount = static_cast<uint32_t>(indices.size());   // 36
}

void vsp::Renderer::destroyCube()
{
	destroyBuffer(m_ctx->allocator(), m_indexBuffer);
	destroyBuffer(m_ctx->allocator(), m_vertexBuffer);
	m_indexCount = 0;
}

void vsp::Renderer::createDepth()
{
	m_depthImage = createImage(m_ctx->allocator(), m_ctx->device(), m_swapchain.extent(), kDepthFormat,
		VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
}

void vsp::Renderer::destroyDepth()
{
	destroyImage(m_ctx->allocator(), m_ctx->device(), m_depthImage);
}

vsp::RendererInfo vsp::Renderer::info() const
{
	RendererInfo i;
	i.gpuName     = m_ctx->gpuName();
	i.extent      = m_swapchain.extent();
	i.imageCount  = m_swapchain.imageCount();
	i.presentMode = m_swapchain.presentMode();
	return i;
}
