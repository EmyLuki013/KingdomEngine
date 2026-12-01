#ifndef VIEWPORT_WINDOW_H
#define VIEWPORT_WINDOW_H

#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/ImGui/ImWindow.h>

#include "KingdomEditor/Project/ProjectManager.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace Editor
{
	class ViewportWindow : public KE::ImWindow
	{
	public:
		ViewportWindow()
			: KE::ImWindow("Viewport", 0, 0, 0, 0, true, false, KE::DockSide::MAIN)
			, viewCenterX(0.0f)
			, viewCenterY(0.0f)
			, zoom(1.0f)
			, isPanning(false)
			, cameraManuallyAdjusted(false)
		{
		}

		void OnReady() override
		{

		}

		void OnRender() override
		{
			GLint bound = 0;
			glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound);
			if (bound != 0)
			{
				LOG_ERROR("Viewport render com FBO " + std::to_string(bound) + " bound — pulando para evitar feedback loop");
				return;
			}
			const ImVec2 available = ImGui::GetContentRegionAvail();
			const float window_width = available.x;
			const float window_height = available.y;
			if (window_width <= 0.0f || window_height <= 0.0f)
				return;

			const ImVec2 pos = ImGui::GetCursorScreenPos();
			const ImVec2 max(pos.x + window_width, pos.y + window_height);
			const Project* project = ProjectManager::Get().GetLoadedProject();
			const int sceneWidth = project ? project->properties.windowProperties.width : 0;
			const int sceneHeight = project ? project->properties.windowProperties.height : 0;
			const bool hasSceneResolution = sceneWidth > 0 && sceneHeight > 0;
			const float viewportAspect = window_width / window_height;
			const float sceneAspect = hasSceneResolution
				? static_cast<float>(sceneWidth) / static_cast<float>(sceneHeight)
				: viewportAspect;
			const std::string projectPath = project ? project->properties.path : std::string();
			if (cameraProjectPath != projectPath || lastSceneWidth != sceneWidth ||
				lastSceneHeight != sceneHeight)
			{
				cameraProjectPath = projectPath;
				lastSceneWidth = sceneWidth;
				lastSceneHeight = sceneHeight;
				viewCenterX = 0.0f;
				viewCenterY = 0.0f;
				cameraManuallyAdjusted = false;
			}
			if (!cameraManuallyAdjusted)
				zoom = std::clamp(std::min(1.0f, viewportAspect / sceneAspect), 0.05f, 50.0f);

			const float gridCenterX = viewCenterX;
			const float gridCenterY = viewCenterY;
			const float gridZoom = zoom;
			const float gridSceneAspect = sceneAspect;
			KE::Application* application = KE::Application::GetInstance();
			const bool isEditingScene = application && !application->IsRuntimeSceneRunning();
			if (isEditingScene)
				UpdateCamera(pos, available);
			else
				isPanning = false;
			if (application)
			{
				application->SetSceneViewportSize(window_width, window_height);
				if (isEditingScene)
					application->SetSceneViewCamera(viewCenterX, viewCenterY, zoom);
			}

			glViewport(0, 0, static_cast<GLsizei>(window_width), static_cast<GLsizei>(window_height));

			ImDrawList* drawList = ImGui::GetWindowDrawList();
			drawList->AddImage(
				(ImTextureID)KE::Renderer::GetFramebuffer().GetTextureID(),
				pos,
				max,
				ImVec2(0, 1),
				ImVec2(1, 0));
			if (isEditingScene)
				RenderGrid(drawList, pos, available, gridCenterX, gridCenterY,
					gridZoom, gridSceneAspect);
			ImGui::Dummy(available);
		}

	private:
		void UpdateCamera(const ImVec2& viewportPos, const ImVec2& viewportSize)
		{
			ImGuiIO& io = ImGui::GetIO();
			const ImVec2 viewportMax(
				viewportPos.x + viewportSize.x,
				viewportPos.y + viewportSize.y);
			const bool hovered = ImGui::IsWindowHovered() &&
				ImGui::IsMouseHoveringRect(viewportPos, viewportMax);

			if (hovered && io.KeyCtrl && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
				isPanning = true;

			if (isPanning && io.KeyCtrl && ImGui::IsMouseDown(ImGuiMouseButton_Right))
			{
				const float viewHeight = BaseViewHeight / zoom;
				const float worldPerPixel = viewHeight / viewportSize.y;
				viewCenterX -= io.MouseDelta.x * worldPerPixel;
				viewCenterY += io.MouseDelta.y * worldPerPixel;
				if (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f)
					cameraManuallyAdjusted = true;
			}
			else
			{
				isPanning = false;
			}

			if (hovered && io.MouseWheel != 0.0f)
			{
				const float u = (io.MousePos.x - viewportPos.x) / viewportSize.x;
				const float v = (io.MousePos.y - viewportPos.y) / viewportSize.y;
				const float aspect = viewportSize.x / viewportSize.y;
				const float oldViewHeight = BaseViewHeight / zoom;
				const float anchorX = viewCenterX + (u - 0.5f) * oldViewHeight * aspect;
				const float anchorY = viewCenterY + (0.5f - v) * oldViewHeight;

				const float previousZoom = zoom;
				zoom = std::clamp(zoom * std::pow(1.2f, io.MouseWheel), 0.05f, 50.0f);
				const float newViewHeight = BaseViewHeight / zoom;
				viewCenterX = anchorX - (u - 0.5f) * newViewHeight * aspect;
				viewCenterY = anchorY - (0.5f - v) * newViewHeight;
				if (zoom != previousZoom)
					cameraManuallyAdjusted = true;
			}

			viewCenterX = std::clamp(viewCenterX, -1000000.0f, 1000000.0f);
			viewCenterY = std::clamp(viewCenterY, -1000000.0f, 1000000.0f);
		}

		void RenderGrid(ImDrawList* drawList, const ImVec2& viewportPos,
			const ImVec2& viewportSize, float centerX, float centerY,
			float currentZoom, float sceneAspect) const
		{
			const float viewHeight = BaseViewHeight / currentZoom;
			const float aspect = viewportSize.x / viewportSize.y;
			const float halfHeight = viewHeight * 0.5f;
			const float halfWidth = halfHeight * aspect;
			const float left = centerX - halfWidth;
			const float right = centerX + halfWidth;
			const float bottom = centerY - halfHeight;
			const float top = centerY + halfHeight;
			const float spacing = GetGridSpacing(viewHeight);
			const float sceneHalfHeight = BaseViewHeight * 0.5f;
			const float sceneHalfWidth = sceneHalfHeight * sceneAspect;
			const float sceneLeft = -sceneHalfWidth;
			const float sceneRight = sceneHalfWidth;
			const float sceneBottom = -sceneHalfHeight;
			const float sceneTop = sceneHalfHeight;
			const float gridLeft = std::max(left, sceneLeft);
			const float gridRight = std::min(right, sceneRight);
			const float gridBottom = std::max(bottom, sceneBottom);
			const float gridTop = std::min(top, sceneTop);
			const ImVec2 viewportMax(
				viewportPos.x + viewportSize.x,
				viewportPos.y + viewportSize.y);
			const auto worldToScreen = [&](float worldX, float worldY)
			{
				return ImVec2(
					viewportPos.x + (worldX - left) / (right - left) * viewportSize.x,
					viewportPos.y + (top - worldY) / (top - bottom) * viewportSize.y);
			};

			drawList->PushClipRect(viewportPos, viewportMax, true);
			if (gridLeft <= gridRight && gridBottom <= gridTop)
			{
				for (int index = static_cast<int>(std::ceil(gridLeft / spacing));
					index <= static_cast<int>(std::floor(gridRight / spacing)); ++index)
				{
					const float worldX = index * spacing;
					const bool isAxis = index == 0;
					drawList->AddLine(
						worldToScreen(worldX, sceneTop),
						worldToScreen(worldX, sceneBottom),
						isAxis ? IM_COL32(180, 145, 115, 150) : IM_COL32(150, 165, 185, 65),
						isAxis ? 1.5f : 1.0f);
				}

				for (int index = static_cast<int>(std::ceil(gridBottom / spacing));
					index <= static_cast<int>(std::floor(gridTop / spacing)); ++index)
				{
					const float worldY = index * spacing;
					const bool isAxis = index == 0;
					drawList->AddLine(
						worldToScreen(sceneLeft, worldY),
						worldToScreen(sceneRight, worldY),
						isAxis ? IM_COL32(180, 145, 115, 150) : IM_COL32(150, 165, 185, 65),
						isAxis ? 1.5f : 1.0f);
				}
			}

			drawList->AddRect(
				worldToScreen(sceneLeft, sceneTop),
				worldToScreen(sceneRight, sceneBottom),
				IM_COL32(245, 245, 245, 240),
				0.0f,
				0,
				3.0f);
			drawList->PopClipRect();
		}

		static float GetGridSpacing(float viewHeight)
		{
			const float targetSpacing = viewHeight / 10.0f;
			const float decade = std::pow(10.0f, std::floor(std::log10(targetSpacing)));
			const float normalized = targetSpacing / decade;
			const float multiplier = normalized < 1.5f ? 1.0f :
				normalized < 3.5f ? 2.0f : normalized < 7.5f ? 5.0f : 10.0f;
			return decade * multiplier;
		}

		static constexpr float BaseViewHeight = 10.0f;
		float viewCenterX;
		float viewCenterY;
		float zoom;
		bool isPanning;
		bool cameraManuallyAdjusted;
		std::string cameraProjectPath;
		int lastSceneWidth = 0;
		int lastSceneHeight = 0;
	};
}

#endif
