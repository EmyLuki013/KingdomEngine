#ifndef GAME_WINDOW_H
#define GAME_WINDOW_H

#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/ImGui/ImWindow.h>
#include <KingdomEngine/Renderer/Renderer.h>

#include "KingdomEditor/Project/ProjectManager.h"

#include <cstdint>

namespace Editor
{
	class GameWindow : public KE::ImWindow
	{
	public:
		GameWindow() : KE::ImWindow("Game", 0, 0, 0, 0, false, false, KE::DockSide::MAIN)
		{
		}

		void OnReady() override
		{
		}

		void OnRender() override
		{
			KE::Application* application = KE::Application::GetInstance();
			if (!application || !application->IsRuntimeSceneRunning())
			{
				ImGui::TextDisabled("Run the project to view the game");
				return;
			}

			const Project* project = ProjectManager::Get().GetLoadedProject();
			if (!project)
			{
				ImGui::TextDisabled("No project is loaded");
				return;
			}

			const int renderWidth = project->properties.windowProperties.width;
			const int renderHeight = project->properties.windowProperties.height;
			if (renderWidth <= 0 || renderHeight <= 0)
			{
				ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
					"Project resolution must be greater than zero");
				return;
			}

			GLint bound = 0;
			glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
			if (bound != 0)
			{
				LOG_ERROR("Game panel render com FBO " + std::to_string(bound) +
					" bound - skipping to avoid feedback loop");
				return;
			}

			application->SetSceneViewportSize(static_cast<float>(renderWidth),
				static_cast<float>(renderHeight));

			const ImVec2 available = ImGui::GetContentRegionAvail();
			if (available.x <= 0.0f || available.y <= 0.0f)
				return;

			const float targetAspect = static_cast<float>(renderWidth) /
				static_cast<float>(renderHeight);
			ImVec2 imageSize = available;
			if (available.x / available.y > targetAspect)
				imageSize.x = available.y * targetAspect;
			else
				imageSize.y = available.x / targetAspect;

			const ImVec2 cursor = ImGui::GetCursorScreenPos();
			const ImVec2 imageMin(
				cursor.x + (available.x - imageSize.x) * 0.5f,
				cursor.y + (available.y - imageSize.y) * 0.5f);
			const ImVec2 imageMax(imageMin.x + imageSize.x, imageMin.y + imageSize.y);
			const ImTextureID texture = (ImTextureID)(uintptr_t)
				KE::Renderer::GetFramebuffer().GetTextureID();
			ImDrawList* drawList = ImGui::GetWindowDrawList();
			drawList->AddImage(texture, imageMin, imageMax, ImVec2(0, 1), ImVec2(1, 0));
			drawList->AddRect(imageMin, imageMax, IM_COL32(75, 220, 110, 255), 0.0f, 0, 3.0f);
			ImGui::Dummy(available);
		}
	};
}

#endif
