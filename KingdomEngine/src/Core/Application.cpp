#include "KingdomEngine/Core/Application.h"
#include "KingdomEngine/ImGui/ImWindowManager.h"
#include "KingdomEngine/Renderer/OpenGL/TextureManager.h"

#include <algorithm>
#include <chrono>
#include <glm/gtc/matrix_transform.hpp>

namespace KE
{
	Application* Application::instance = nullptr;

	Application::Application(bool isGameApplication)
		: imguiManager(ImGuiManager::Get())
	{
		instance = this;
	    LOG_INFO(isGameApplication);
		isRunning = true;
		Application::isGameApplication = isGameApplication;

		REGISTER_EVENT_LISTENER(&appEvent);	
		REGISTER_EVENT_LISTENER(&imguiEvent);
		
		Renderer::Init();
		CreateMainWindow();
	}

	Application::~Application()
	{
		TextureManager::Clear();
		if (instance == this)
			instance = nullptr;
	}

	Application* Application::GetInstance()
	{
		return instance;
	}

	void Application::SetSceneViewportSize(float width, float height)
	{
		if (width > 0.0f && height > 0.0f)
		{
			sceneViewportWidth = width;
			sceneViewportHeight = height;
		}
	}

	bool Application::StartRuntimeScene(const std::filesystem::path& scenePath,
		const std::filesystem::path& assetRoot, std::string& error)
	{
		error.clear();
		if (runtimeScene)
		{
			error = "A runtime scene is already active";
			return false;
		}

		std::unique_ptr<Scene> loadedScene = Scene::LoadFromFile(scenePath, error);
		if (!loadedScene)
			return false;

		loadedScene->SetAssetRoot(assetRoot);
		runtimeScene = std::move(loadedScene);
		return true;
	}

	void Application::StopRuntimeScene()
	{
		runtimeScene.reset();
	}

	// IMGUI
	void Application::ActivateImGui()
	{
		imguiManager.Setup(window.Get(), true);
		imguiManager.Enable();
	}

	void Application::DisableImGui()
	{
		imguiManager.Disable();
	}

	void Application::CreateMainWindow()
	{
	    if (isGameApplication)
		{
			OS::SetCurrentDir(OS::GetCurrentDir() + "\\..");
		}
		else
		{
			window.properties.isMaximized = true;
		}

		if (!window.Create())
		{
			Quit();
			return;
		}
		SetSceneViewportSize(static_cast<float>(window.properties.width),
			static_cast<float>(window.properties.height));

		Renderer::SetContext(window.Get());
		
		Renderer::InitGL();
		
		Renderer::CheckOpenGLVersion(window.Get());

        Renderer::GetFramebuffer().Create(window.properties.width, window.properties.height);

        //load shaders
        if (Renderer::GetVersion().glVersion == GLVersion::OpenGL2)
        {
            Renderer::GetDefaultShader().LoadShaders(Core::SHADERS_GL2 + "\\sprite.vert", Core::SHADERS_GL2 + "\\sprite.frag");
        }
        else if (Renderer::GetVersion().glVersion == GLVersion::OpenGL3)
        {
            Renderer::GetDefaultShader().LoadShaders(Core::SHADERS_GL3 + "\\sprite.vert", Core::SHADERS_GL3 + "\\sprite.frag");
        }

        sprite.LoadTexture(Core::RESOURCES_DIR + "\\empty.png");
	}

	void Application::DisableApplication()
	{
	    sprite.Delete();
		DisableImGui();
		Renderer::GetFramebuffer().Delete();
		TextureManager::OnContextLost();
		window.Destroy();
		Renderer::ClearContext();
	}

	void Application::EventHandle()
	{
		OnEvent(appEvent.eventType);
		
		switch (appEvent.eventType)
		{
		case EventType::LoadGL3:
			DisableApplication();
			Renderer::SetGLVersion(OpenGL3);
			CreateMainWindow();
			if (window.Get() != nullptr)
			{
				ActivateImGui();
				ImWindowManager::Get().OnReadyAllWindows();
			}
			appEvent.eventType = EventType::None;
			break;
		case EventType::LoadGL2:
			DisableApplication();
			Renderer::SetGLVersion(OpenGL2);
			CreateMainWindow();
			if (window.Get() != nullptr)
			{
				ActivateImGui();
				ImWindowManager::Get().OnReadyAllWindows();
			}
			appEvent.eventType = EventType::None;
			break;
        case EventType::WindowClose:
			if (!imguiManager.IsEnabled())
                Quit();
			appEvent.eventType = EventType::None;
			break;
		default:
			break;
		}
	}

	void Application::Run()
	{
		OnReady();

		auto previousFrameTime = std::chrono::steady_clock::now();
		auto lastSlowFrameLog = std::chrono::steady_clock::time_point{};
		int traceFramesRemaining = 0;
		while (isRunning)
		{
			const auto currentFrameTime = std::chrono::steady_clock::now();
			const float deltaTime = std::min(
				std::chrono::duration<float>(currentFrameTime - previousFrameTime).count(), 0.1f);
			previousFrameTime = currentFrameTime;

			traceFramesRemaining = std::max(traceFramesRemaining, requestedFrameDiagnostics);
			requestedFrameDiagnostics = 0;
			const bool traceFrame = traceFramesRemaining > 0;
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: frame start");

			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: before ImGui::NewFrame");
            imguiManager.CreateNewFrame();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after ImGui::NewFrame");

			double sceneUpdateMilliseconds = 0.0;
			double sceneRenderMilliseconds = 0.0;
			double imguiBuildMilliseconds = 0.0;
			double imguiRenderMilliseconds = 0.0;
			double presentationMilliseconds = 0.0;
			double windowUpdateMilliseconds = 0.0;

			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: before OnUpdate");
			OnUpdate();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after OnUpdate");
			Scene* scene = runtimeScene ? runtimeScene.get() : sceneManager.GetActiveScene();
			if (scene)
			{
				if (traceFrame)
					LOG_INFO("Texture assignment frame trace: before PrepareRenderResources");
				scene->PrepareRenderResources();
				if (traceFrame)
					LOG_INFO("Texture assignment frame trace: after PrepareRenderResources");
			}

			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: before framebuffer bind and clear");
			Renderer::GetFramebuffer().Bind();
			Renderer::Clear();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after framebuffer bind and clear");
			if (scene)
			{
				const auto sceneUpdateStart = std::chrono::steady_clock::now();
				if (isGameApplication || runtimeScene)
					scene->Update(deltaTime);
				sceneUpdateMilliseconds =
					std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - sceneUpdateStart).count();

				constexpr float viewHeight = 10.0f;
				const float aspect = sceneViewportWidth / sceneViewportHeight;
				const float halfHeight = viewHeight * 0.5f;
				const float halfWidth = halfHeight * aspect;
				const glm::mat4 viewProjection = glm::ortho(
					-halfWidth, halfWidth, -halfHeight, halfHeight, -100.0f, 100.0f);
				const auto sceneRenderStart = std::chrono::steady_clock::now();
				if (traceFrame)
					LOG_INFO("Texture assignment frame trace: before Scene::Render");
				scene->Render(viewProjection);
				if (traceFrame)
					LOG_INFO("Texture assignment frame trace: after Scene::Render");
				Renderer::LogOpenGLErrors("scene render");
				sceneRenderMilliseconds =
					std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - sceneRenderStart).count();
			}
			Renderer::GetFramebuffer().Unbind();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after framebuffer unbind");

			// IMGUI DOCKSPACE
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: before dockspace build");
			imguiManager.BeginDockspace();
			if (imguiManager.IsEnabled())
			{
				OnDockspaceUpdate();
				OnMenuBarRender();
			}
			imguiManager.EndDockspace();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after dockspace build");

			// render client-application imgui
			if (imguiManager.IsEnabled())
			{
				const auto imguiBuildStart = std::chrono::steady_clock::now();
				if (traceFrame)
					LOG_INFO("Texture assignment frame trace: before OnImGuiRender");
				OnImGuiRender();
				if (traceFrame)
					LOG_INFO("Texture assignment frame trace: after OnImGuiRender");
				imguiBuildMilliseconds =
					std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - imguiBuildStart).count();
			}

			const auto imguiRenderStart = std::chrono::steady_clock::now();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: before ImGui::Render");
            imguiManager.Render();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after ImGui::Render");
			imguiRenderMilliseconds =
				std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - imguiRenderStart).count();

            if (!imguiManager.IsEnabled())
			{
				const auto presentationStart = std::chrono::steady_clock::now();
				Renderer::GetFramebuffer().Draw(window.properties.width, window.properties.height);
				sprite.Draw();
				presentationMilliseconds =
					std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - presentationStart).count();
			}

			const auto windowUpdateStart = std::chrono::steady_clock::now();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: before Window::Update");
			window.Update(traceFrame);
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after Window::Update");
			windowUpdateMilliseconds =
				std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - windowUpdateStart).count();

			const double frameMilliseconds =
				std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - currentFrameTime).count();
			const auto frameEndTime = std::chrono::steady_clock::now();
			if (frameMilliseconds >= 100.0 &&
				frameEndTime - lastSlowFrameLog >= std::chrono::seconds(1))
			{
				LOG_WARN("Slow frame diagnostics: total_ms=" + std::to_string(frameMilliseconds) +
					", scene_update_ms=" + std::to_string(sceneUpdateMilliseconds) +
					", scene_render_ms=" + std::to_string(sceneRenderMilliseconds) +
					", ui_build_ms=" + std::to_string(imguiBuildMilliseconds) +
					", imgui_render_ms=" + std::to_string(imguiRenderMilliseconds) +
					", presentation_ms=" + std::to_string(presentationMilliseconds) +
					", window_update_ms=" + std::to_string(windowUpdateMilliseconds));
				lastSlowFrameLog = frameEndTime;
			}
			
			PROCESS_ALL_EVENTS();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: after event processing");
			EventHandle();
			if (traceFrame)
				LOG_INFO("Texture assignment frame trace: frame end");
			if (traceFrame)
				--traceFramesRemaining;
		}
	}

	void Application::Quit()
	{
		isRunning = false;
	}
}
