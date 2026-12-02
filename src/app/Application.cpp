#include "Application.h"

#include <format>

#include "../core/Log.h"

#include <cmath>

vsp::Application::Application()
	: m_window(WindowDesc{})
{
	m_vk.init({}, m_window);
	m_renderer.init(m_vk, m_window);
	m_ui.init(m_vk, m_window, m_renderer.colorFormat(), kDepthFormat, m_renderer.imageCount());
	log::info("Application started");
}

vsp::Application::~Application()
{
	log::info("Application shutting down");
	m_ui.shutdown();           // before the renderer: it waits for the GPU, then frees ImGui's buffers
	m_renderer.shutdown();     // before the device it was created from
	m_vk.shutdown();
}

void vsp::Application::run()
{
	using clock = std::chrono::steady_clock;
	auto last = clock::now();

	while (!m_window.shouldClose()) {
		m_window.pollEvents();

		//if (m_window.consumeResizedFlag())
		//{
		//	auto e = m_window.framebufferExtent();
		//	vsp::log::info("Resized to {}x{}", e.width, e.height);
		//}

		// ---- Delta Time ---
		auto now = clock::now();
		double dt = std::chrono::duration<double>(now - last).count();
		last = now;
		m_time += dt;

		// ---- Animation: spin the object (the UI shows the angle changing) ----
		if (m_state.autoSpin) {
			float& yaw = m_state.object.rotationDeg.y;
			yaw = std::fmod(yaw + m_state.spinSpeed * static_cast<float>(dt), 360.0f);
		}

		// ---- UI: build this frame's windows ----
		m_ui.beginFrame();
		m_panels.draw(m_state, m_camera, m_renderer.info(), static_cast<float>(dt));
		m_ui.endFrame();

		// ---- Camera: only when the mouse isn't busy with the UI ----
		const InputState& in = m_input.update(m_window);   // always update: keeps the delta correct
		if (!m_ui.wantsMouse()) {
			if (in.left)                m_camera.orbit(in.mouseDelta.x, in.mouseDelta.y);
			if (in.right || in.middle)  m_camera.pan(in.mouseDelta.x, in.mouseDelta.y);
			if (in.scroll != 0.0f)      m_camera.zoom(in.scroll);
		}

		m_renderer.drawFrame(m_time, m_camera, m_state.object, m_state.render, m_ui);

		updateTitle(dt);
	}
}

void vsp::Application::updateTitle(double dt)
{
	m_titleTimer += dt;
	++m_frameSinceTitle;

	if (m_titleTimer >= 0.5)
	{
		double fps = m_frameSinceTitle / m_titleTimer;
		double ms = 1000.0 / fps;
		m_window.setTitle(std::format("Vulkan Shader Playground | {:.0f} FPS | {:.2f} ms", fps, ms));
		m_titleTimer = 0.0;
		m_frameSinceTitle = 0;
	}
}
