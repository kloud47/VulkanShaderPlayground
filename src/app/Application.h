#pragma once

#include "../core/Window.h"
#include "../vk/VulkanContext.h"
#include "renderer/Renderer.h"
#include "core/Input.h"
#include "scene/Camera.h"
#include "ui/ImGuiLayer.h"
#include "ui/PlaygroundUI.h"

#include <chrono>

namespace vsp {

	class Application {
	public:
		Application();
		~Application();

		Application(const Application&) = delete;
		Application& operator=(const Application&) = delete;

		void run();      // The main loop:

	private:
		void updateTitle(double dt);

		Window		  m_window;
		VulkanContext m_vk;
		Renderer      m_renderer;
		Input         m_input;
		OrbitCamera   m_camera;
		ImGuiLayer    m_ui;
		PlaygroundUI  m_panels;
		PlaygroundState m_state;      // everything the panels edit

		double m_time			 = 0.0;
		double m_titleTimer		 = 0.0;
		double m_frameSinceTitle = 0.0;
	};
}