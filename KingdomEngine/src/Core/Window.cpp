#include "KingdomEngine/Core/Window.h"
#include "KingdomEngine/Core/Input.h"
#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Events/Event.h"
#include "KingdomEngine/ImGui/ImGuiManager.h"

#include <ImGui/imgui_impl_sdl2.h>

namespace KE
{
	Window::Window()
		: window(nullptr)
		, wasMinimized(false)
	{

	}

	Window::Window(const std::string& title, int width, int height, bool maximized)
		: window(nullptr)
		, wasMinimized(false)
	{
		properties.title = title;
		properties.width = width;
		properties.height = height;
		properties.isMaximized = maximized;
	}

	Window::~Window()
	{
		Destroy();
	}

	bool Window::Create()
	{
		//CREATE WINDOW
		window = SDL_CreateWindow(
			properties.title.c_str(),
			SDL_WINDOWPOS_CENTERED,
			SDL_WINDOWPOS_CENTERED,
			properties.width,
			properties.height,
			properties.flags);

		if (window == NULL)
		{
			Destroy();
			LOG_FATAL("Failed to create window");
			return false;
		}
		else
		{
			LOG_INFO("Window created");
		}

		SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

		if (properties.isMaximized)
		{
			SDL_MaximizeWindow(window);
		}

		return true;
	}

	void Window::PollEvents()
	{
		if (!window)
			return;

		wasMinimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
		Input::BeginFrame();
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			Input::ProcessEvent(event);
			if (ImGuiManager::Get().IsEnabled())
				ImGui_ImplSDL2_ProcessEvent(&event);
			if (event.type == SDL_DROPFILE && event.drop.file)
			{
				droppedFiles.emplace_back(event.drop.file);
				SDL_free(event.drop.file);
			}
			if (event.type == SDL_QUIT)
				DISPATCH_EVENT(EventType::WindowClose);
			if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(window))
				DISPATCH_EVENT(EventType::WindowClose);
		}
		Input::UpdateMousePosition();
	}

	void Window::Update()
	{
		if (!window)
			return;
		const bool isMinimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
		if (isMinimized != wasMinimized)
		{
			if (!isMinimized && SDL_GL_GetCurrentContext())
				Renderer::GetFramebuffer().Validate();
		}

		if (isMinimized)
		{
			SDL_Delay(10);
		}
		else if (!wasMinimized)
		{
			SDL_GL_SwapWindow(window);
		}

		//update window size properties
		const int oldWidth = properties.width;
		const int oldHeight = properties.height;
		SDL_GetWindowSize(window, &properties.width, &properties.height);
		if (properties.width != oldWidth || properties.height != oldHeight)
		{
			if (SDL_GL_GetCurrentContext())
			{
				int drawableWidth = 0;
				int drawableHeight = 0;
				SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
				Renderer::GetFramebuffer().Resize(drawableWidth, drawableHeight);
			}
		}
	}

	std::vector<std::string> Window::TakeDroppedFiles()
	{
		std::vector<std::string> files;
		files.swap(droppedFiles);
		return files;
	}

	void Window::Destroy()
	{
		if (window)
		{
			SDL_GL_DeleteContext(Renderer::GetContext());
			SDL_DestroyWindow(window);
			SDL_Quit();
		}
	}

	void Window::SetTitle(const std::string& title)
	{
	    SDL_SetWindowTitle(window, title.c_str());
	}
	
	void Window::SetSize(int width, int height)
	{
		SDL_SetWindowSize(window, width, height);
	}
}
