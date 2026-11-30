#include "KingdomEngine/Core/Window.h"
#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Events/Event.h"
#include "KingdomEngine/ImGui/ImGuiManager.h"

#include <ImGui/imgui_impl_sdl2.h>

#include <chrono>
#include <cstddef>
#include <sstream>

namespace KE
{
	Window::Window()
		: window(nullptr)
	{

	}

	Window::Window(const std::string& title, int width, int height, bool maximized)
		: window(nullptr)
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
		// DEBUG: Listar drivers de vídeo disponíveis
		int numDrivers = SDL_GetNumVideoDrivers();
		LOG_INFO("Available SDL video drivers:");
		for (int i = 0; i < numDrivers; i++) {
			LOG_INFO("  " + std::string(SDL_GetVideoDriver(i)));
		}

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

	void Window::Update(bool traceDiagnostics)
	{
		const auto windowFlagsStart = std::chrono::steady_clock::now();
		const bool wasMinimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
		const double windowFlagsMilliseconds =
			std::chrono::duration<double, std::milli>(
				std::chrono::steady_clock::now() - windowFlagsStart).count();
		if (traceDiagnostics || windowFlagsMilliseconds >= 50.0)
			LOG_INFO("SDL_GetWindowFlags completed: elapsed_ms=" +
				std::to_string(windowFlagsMilliseconds));

		const auto eventPollingStart = std::chrono::steady_clock::now();
		std::size_t eventCount = 0;
		double longestEventHandlingMilliseconds = 0.0;
		Uint32 longestEventType = 0;
		SDL_Event event;
		while (true)
		{
			const auto pollStart = std::chrono::steady_clock::now();
			if (traceDiagnostics)
				LOG_INFO("Window update trace: before SDL_PollEvent");
			const bool hasEvent = SDL_PollEvent(&event) != 0;
			const double pollMilliseconds =
				std::chrono::duration<double, std::milli>(
					std::chrono::steady_clock::now() - pollStart).count();
			if (traceDiagnostics)
				LOG_INFO(std::string("Window update trace: after SDL_PollEvent, has_event=") +
					(hasEvent ? "true" : "false") + ", elapsed_ms=" +
					std::to_string(pollMilliseconds));
			else if (pollMilliseconds >= 50.0)
				LOG_WARN("SDL_PollEvent took " + std::to_string(pollMilliseconds) + " ms");
			if (!hasEvent)
				break;

			++eventCount;
			const auto eventHandlingStart = std::chrono::steady_clock::now();
			if (traceDiagnostics)
				LOG_INFO("Window update trace: before SDL event handling, type=" +
					std::to_string(event.type));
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
			const double eventHandlingMilliseconds =
				std::chrono::duration<double, std::milli>(
					std::chrono::steady_clock::now() - eventHandlingStart).count();
			if (eventHandlingMilliseconds > longestEventHandlingMilliseconds)
			{
				longestEventHandlingMilliseconds = eventHandlingMilliseconds;
				longestEventType = event.type;
			}
			if (traceDiagnostics)
				LOG_INFO("Window update trace: after SDL event handling, type=" +
					std::to_string(event.type) + ", elapsed_ms=" +
					std::to_string(eventHandlingMilliseconds));
		}
		const double eventPollingMilliseconds =
			std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - eventPollingStart).count();
		if (traceDiagnostics || eventPollingMilliseconds >= 50.0)
			LOG_INFO("Window event polling completed: elapsed_ms=" +
				std::to_string(eventPollingMilliseconds) + ", event_count=" +
				std::to_string(eventCount) + ", slowest_event_type=" +
				std::to_string(longestEventType) + ", slowest_event_ms=" +
				std::to_string(longestEventHandlingMilliseconds));

		const bool isMinimized = (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
		if (isMinimized != wasMinimized)
		{
			int logicalWidth = 0;
			int logicalHeight = 0;
			int drawableWidth = 0;
			int drawableHeight = 0;
			SDL_GetWindowSize(window, &logicalWidth, &logicalHeight);
			SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
			LOG_WARN(std::string("Window ") + (isMinimized ? "minimized" : "restored") +
				": logical_size=" + std::to_string(logicalWidth) + "x" +
				std::to_string(logicalHeight) + ", drawable_size=" +
				std::to_string(drawableWidth) + "x" + std::to_string(drawableHeight) +
				", gl_context_active=" + std::to_string(SDL_GL_GetCurrentContext() != nullptr));
			if (!isMinimized && SDL_GL_GetCurrentContext())
				Renderer::GetFramebuffer().LogStatus("window restore");
		}

		if (isMinimized)
		{
			if (traceDiagnostics)
				LOG_INFO("Window update trace: minimized; delaying instead of swapping");
			SDL_Delay(10);
		}
		else if (!wasMinimized)
		{
			if (traceDiagnostics)
				LOG_INFO("Window update trace: before SDL_GL_SwapWindow");
			const auto swapStart = std::chrono::steady_clock::now();
			SDL_GL_SwapWindow(window);
			const double swapMilliseconds =
				std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - swapStart).count();
			if (traceDiagnostics || swapMilliseconds >= 50.0)
				LOG_INFO("SDL_GL_SwapWindow completed: elapsed_ms=" +
					std::to_string(swapMilliseconds));
		}
		else if (traceDiagnostics)
			LOG_INFO("Window update trace: skipped swap on first frame after restore");

		//update window size properties
		const int oldWidth = properties.width;
		const int oldHeight = properties.height;
		SDL_GetWindowSize(window, &properties.width, &properties.height);
		if (properties.width != oldWidth || properties.height != oldHeight)
		{
			int drawableWidth = 0;
			int drawableHeight = 0;
			SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
			LOG_INFO("Window size updated: logical_size=" + std::to_string(properties.width) +
				"x" + std::to_string(properties.height) + ", drawable_size=" +
				std::to_string(drawableWidth) + "x" + std::to_string(drawableHeight));
			if (SDL_GL_GetCurrentContext())
				Renderer::GetFramebuffer().Resize(drawableWidth, drawableHeight);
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
