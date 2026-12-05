#include "KingdomEngine/Core/Application.h"
#include "KingdomEngine/ImGui/ImWindowManager.h"
#include "KingdomEngine/Renderer/OpenGL/TextureManager.h"
#include "KingdomEngine/Scene/Camera3DComponent.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <SDL/SDL.h>
#include <SDL/SDL_mixer.h>
#include <SDL/SDL_ttf.h>

namespace KE
{
	Application* Application::instance = nullptr;

	Application::Application(bool isGameApplication)
		: imguiManager(ImGuiManager::Get())
	{
		ttfInitialized = false;
		mixerInitialized = false;
		mixerInitAttempted = false;
		instance = this;
		SDL_version sdlVersion;
		SDL_GetVersion(&sdlVersion);
		LOG_INFO("SDL version: " + std::to_string(sdlVersion.major) + "." +
			std::to_string(sdlVersion.minor) + "." + std::to_string(sdlVersion.patch));
	    LOG_INFO(isGameApplication);
		isRunning = true;
		Application::isGameApplication = isGameApplication;

		REGISTER_EVENT_LISTENER(&appEvent);	
		REGISTER_EVENT_LISTENER(&imguiEvent);
		
		Renderer::Init();
		const SDL_version* mixerVersion = Mix_Linked_Version();
		if (mixerVersion)
			LOG_INFO("SDL_mixer version: " + std::to_string(mixerVersion->major) + "." +
				std::to_string(mixerVersion->minor) + "." + std::to_string(mixerVersion->patch));

		const int requestedMixerCodecs = MIX_INIT_FLAC | MIX_INIT_MOD | MIX_INIT_MP3 |
			MIX_INIT_OGG | MIX_INIT_MID | MIX_INIT_OPUS | MIX_INIT_WAVPACK;
		const int initializedMixerCodecs = Mix_Init(requestedMixerCodecs);
		mixerInitAttempted = true;
		if ((initializedMixerCodecs & requestedMixerCodecs) != requestedMixerCodecs)
			LOG_WARN("SDL_mixer could not initialize support for every optional audio codec");
		if (Mix_OpenAudio(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT,
			MIX_DEFAULT_CHANNELS, 2048) == 0)
		{
			mixerInitialized = true;
			LOG_INFO("SDL_mixer audio device opened");
		}
		else
		{
			LOG_ERROR("Failed to open SDL_mixer audio device: " + std::string(Mix_GetError()));
		}

		if (TTF_Init() == 0)
		{
			ttfInitialized = true;
			const SDL_version* ttfVersion = TTF_Linked_Version();
			if (ttfVersion)
				LOG_INFO("SDL_ttf version: " + std::to_string(ttfVersion->major) + "." +
					std::to_string(ttfVersion->minor) + "." + std::to_string(ttfVersion->patch));
		}
		else
		{
			LOG_ERROR("Failed to initialize SDL_ttf: " + std::string(TTF_GetError()));
		}
		CreateMainWindow();
	}

	Application::~Application()
	{
		StopRuntimeScene();
		sceneManager.ClearActiveScene();
		TextureManager::Clear();
		if (mixerInitialized)
			Mix_CloseAudio();
		if (mixerInitAttempted)
			Mix_Quit();
		if (ttfInitialized)
			TTF_Quit();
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

	void Application::SetSceneViewCamera(float centerX, float centerY, float zoom)
	{
		if (!std::isfinite(centerX) || !std::isfinite(centerY) ||
			!std::isfinite(zoom) || zoom <= 0.0f)
		{
			LOG_WARN("Ignoring invalid scene view camera values");
			return;
		}

		sceneViewCenterX = std::clamp(centerX, -1000000.0f, 1000000.0f);
		sceneViewCenterY = std::clamp(centerY, -1000000.0f, 1000000.0f);
		sceneViewZoom = std::clamp(zoom, 0.05f, 50.0f);
	}

	void Application::SetSceneViewCamera3D(
		const glm::vec3& position, const glm::vec3& target)
	{
		const glm::vec3 direction = position - target;
		const float distanceSquared = glm::dot(direction, direction);
		if (!std::isfinite(position.x) || !std::isfinite(position.y) ||
			!std::isfinite(position.z) || !std::isfinite(target.x) ||
			!std::isfinite(target.y) || !std::isfinite(target.z) ||
			!std::isfinite(distanceSquared) || distanceSquared < 0.0001f)
		{
			LOG_WARN("Ignoring invalid 3D editor camera values");
			return;
		}

		sceneViewCameraPosition = position;
		sceneViewCameraTarget = target;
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

		if (mixerInitialized)
			Mix_HaltMusic();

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
            Renderer::GetMeshShader().LoadShaders(Core::SHADERS_GL2 + "\\mesh.vert", Core::SHADERS_GL2 + "\\mesh.frag");
        }
        else if (Renderer::GetVersion().glVersion == GLVersion::OpenGL3)
        {
            Renderer::GetDefaultShader().LoadShaders(Core::SHADERS_GL3 + "\\sprite.vert", Core::SHADERS_GL3 + "\\sprite.frag");
            Renderer::GetMeshShader().LoadShaders(Core::SHADERS_GL3 + "\\mesh.vert", Core::SHADERS_GL3 + "\\mesh.frag");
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
		while (isRunning)
		{
			window.PollEvents();
			const auto currentFrameTime = std::chrono::steady_clock::now();
			const float deltaTime = std::min(
				std::chrono::duration<float>(currentFrameTime - previousFrameTime).count(), 0.1f);
			previousFrameTime = currentFrameTime;

            imguiManager.CreateNewFrame();

			OnUpdate();
			Scene* scene = runtimeScene ? runtimeScene.get() : sceneManager.GetActiveScene();
			if (scene)
				scene->PrepareRenderResources();

			Renderer::GetFramebuffer().Bind();
			Renderer::Clear();
			if (scene)
			{
				if (isGameApplication || runtimeScene)
					scene->Update(deltaTime);

				const bool useEditorCamera = !isGameApplication && !runtimeScene;
				const bool usePerspectiveEditorCamera = useEditorCamera &&
					scene->GetMode() != SceneMode::TwoD;
				const Camera3DComponent* gameCamera3D =
					!useEditorCamera && scene->GetMode() != SceneMode::TwoD
					? scene->GetCurrentCamera3D() : nullptr;
				const float aspect = sceneViewportWidth / sceneViewportHeight;
				const Camera2DComponent* gameCamera =
					useEditorCamera ? nullptr : scene->GetCurrentCamera();
				const float zoom = useEditorCamera && !usePerspectiveEditorCamera
					? sceneViewZoom :
					(gameCamera ? gameCamera->GetZoom() : 1.0f);
				const float halfHeight = 5.0f / zoom;
				const float halfWidth = halfHeight * aspect;
				glm::mat4 projection(1.0f);
				glm::mat4 view(1.0f);
				if (usePerspectiveEditorCamera)
				{
					projection = glm::perspective(
						glm::radians(60.0f), aspect, 0.01f, 10000.0f);
					view = glm::lookAt(sceneViewCameraPosition,
						sceneViewCameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));
				}
				else if (gameCamera3D)
				{
					projection = gameCamera3D->GetProjectionMatrix(aspect);
					view = gameCamera3D->GetViewMatrix();
				}
				else
				{
					const float centerX = useEditorCamera ? sceneViewCenterX : 0.0f;
					const float centerY = useEditorCamera ? sceneViewCenterY : 0.0f;
					projection = glm::ortho(
						centerX - halfWidth, centerX + halfWidth,
						centerY - halfHeight, centerY + halfHeight,
						-100.0f, 100.0f);
					if (!useEditorCamera && gameCamera)
						view = gameCamera->GetViewMatrix();
				}
				const glm::mat4 viewProjection = projection * view;
				scene->Render(viewProjection,
					usePerspectiveEditorCamera || gameCamera3D != nullptr);
			}
			Renderer::GetFramebuffer().Unbind();

			// IMGUI DOCKSPACE
			imguiManager.BeginDockspace();
			if (imguiManager.IsEnabled())
			{
				OnDockspaceUpdate();
				OnMenuBarRender();
			}
			imguiManager.EndDockspace();

			// render client-application imgui
			if (imguiManager.IsEnabled())
			{
				OnImGuiRender();
			}

            imguiManager.Render();

            if (!imguiManager.IsEnabled())
			{
				Renderer::GetFramebuffer().Draw(window.properties.width, window.properties.height);
				sprite.Draw();
			}

			window.Update();
			
			PROCESS_ALL_EVENTS();
			EventHandle();
		}
	}

	void Application::Quit()
	{
		isRunning = false;
	}
}
