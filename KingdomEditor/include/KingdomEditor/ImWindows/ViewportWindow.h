#ifndef VIEWPORT_WINDOW_H
#define VIEWPORT_WINDOW_H

#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/ImGui/ImWindow.h>
#include <KingdomEngine/Scene/GameObject.h>
#include <KingdomEngine/Scene/Camera2DComponent.h>
#include <KingdomEngine/Scene/Camera3DComponent.h>
#include <KingdomEngine/Scene/MeshComponent.h>
#include <KingdomEngine/Scene/Scene.h>
#include <KingdomEngine/Scene/SpriteComponent.h>
#include <KingdomEngine/Scene/Transform.h>
#include <KingdomEngine/Renderer/OpenGL/TextureManager.h>

#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/Utils/SceneEditorContext.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cfloat>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <memory>
#include <string>
#include <vector>

namespace Editor
{
	class ViewportWindow : public KE::ImWindow
	{
		enum class GizmoMode
		{
			Select,
			Translate,
			Rotate,
			Scale
		};

		enum class DragHandle
		{
			None,
			TranslateX,
			TranslateY,
			TranslateXY,
			Rotate,
			ScaleX,
			ScaleY,
			ScaleXY,
			TranslateZ,
			RotateX,
			RotateY,
			RotateZ,
			ScaleZ
		};

	public:
		ViewportWindow()
			: KE::ImWindow("Viewport", 0, 0, 0, 0, true, false, KE::DockSide::MAIN)
			, viewCenterX(0.0f)
			, viewCenterY(0.0f)
			, zoom(1.0f)
			, editorCameraTarget(0.0f)
			, editorCameraYaw(-90.0f)
			, editorCameraPitch(60.0f)
			, editorCameraDistance(12.0f)
			, isOrbiting3D(false)
			, isPanning3D(false)
			, isCtrlPanning3D(false)
			, isPanning(false)
			, cameraManuallyAdjusted(false)
			, activeTool(GizmoMode::Translate)
			, activeDrag(DragHandle::None)
			, dragObjectId(0)
			, dragScene(nullptr)
			, dragStartRotation(0.0f)
			, dragStartScale(1.0f)
			, dragStartWorldPosition(0.0f)
			, dragStartParentInverse(1.0f)
			, dragStartMouse(0.0f, 0.0f)
			, dragCenter(0.0f, 0.0f)
			, dragScaleAxis(1.0f, 0.0f)
			, dragLastAngle(0.0f)
			, dragAccumulatedAngle(0.0f)
			, dragPixelsPerWorldUnit(0.0f)
			, dragIs3D(false)
			, dragAxisWorld(1.0f, 0.0f, 0.0f)
			, dragAxisIndex(0)
			, dragStartAxisParameter(0.0f)
			, dragWorldLength(0.0f)
			, dragRotationStartVector(0.0f)
			, dragRotationUsesScreen(false)
			, dragRotationScreenSign(1.0f)
		{
		}

		void OnReady() override
		{
			cameraIconTexture = KE::TextureManager::GetTexture(
				KE::Core::ICONS_DIR + "\\CameraIcon.png");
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

			KE::Application* application = KE::Application::GetInstance();
			const bool isEditingScene = application && !application->IsRuntimeSceneRunning();
			KE::Scene* scene = application
				? application->GetSceneManager().GetActiveScene() : nullptr;
			const bool is3DEditorView = scene &&
				scene->GetMode() != KE::SceneMode::TwoD;
			RenderToolbar(isEditingScene, scene);
			HandleToolShortcuts(isEditingScene);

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
				editorCameraTarget = glm::vec3(0.0f);
				editorCameraYaw = -90.0f;
				editorCameraPitch = 60.0f;
				editorCameraDistance = 12.0f;
			}
			if (!cameraManuallyAdjusted)
				zoom = std::clamp(std::min(1.0f, viewportAspect / sceneAspect), 0.05f, 50.0f);
			const float frameCenterX = viewCenterX;
			const float frameCenterY = viewCenterY;
			const float frameZoom = zoom;

			if (isEditingScene && is3DEditorView)
				UpdateCamera3D(pos, available);
			else if (isEditingScene)
			{
				UpdateCamera(pos, available);
				isOrbiting3D = false;
				isPanning3D = false;
				isCtrlPanning3D = false;
			}
			else
			{
				if (activeDrag != DragHandle::None)
					CancelDrag();
				isPanning = false;
				isOrbiting3D = false;
				isPanning3D = false;
				isCtrlPanning3D = false;
			}
			if (application)
			{
				application->SetSceneViewportSize(window_width, window_height);
				if (isEditingScene)
				{
					if (is3DEditorView)
						application->SetSceneViewCamera3D(
							GetEditorCameraPosition(), editorCameraTarget);
					else
						application->SetSceneViewCamera(viewCenterX, viewCenterY, zoom);
				}
			}

			glViewport(0, 0, static_cast<GLsizei>(window_width), static_cast<GLsizei>(window_height));

			ImDrawList* drawList = ImGui::GetWindowDrawList();
			drawList->AddImage(
				(ImTextureID)KE::Renderer::GetFramebuffer().GetTextureID(),
				pos,
				max,
				ImVec2(0, 1),
				ImVec2(1, 0));
			if (isEditingScene && !is3DEditorView)
			{
				RenderGrid(drawList, pos, available, frameCenterX, frameCenterY,
					frameZoom, sceneAspect);

				if (scene)
				{
					drawList->PushClipRect(pos, max, true);
					RenderCameraIcons2D(scene->GetRootObjects(), drawList, pos, available,
						frameCenterX, frameCenterY, frameZoom);
					drawList->PopClipRect();

					const ImVec2 viewportMax(pos.x + available.x, pos.y + available.y);
					const bool hovered = ImGui::IsWindowHovered() &&
						ImGui::IsMouseHoveringRect(pos, viewportMax);
					HandleGizmoInput(*scene, hovered, pos, available,
						frameCenterX, frameCenterY, frameZoom);
					RenderGizmo(*scene, drawList, pos, available,
						frameCenterX, frameCenterY, frameZoom);
				}
			}
			else if (isEditingScene && is3DEditorView)
			{
				RenderGrid3D(drawList, pos, available);
				if (scene)
				{
					drawList->PushClipRect(pos, max, true);
					RenderCameraIcons3D(scene->GetRootObjects(), drawList, pos, available,
						GetEditorViewProjection(available));
					drawList->PopClipRect();

					const ImVec2 viewportMax(pos.x + available.x, pos.y + available.y);
					const bool hovered = ImGui::IsWindowHovered() &&
						ImGui::IsMouseHoveringRect(pos, viewportMax);
					HandleGizmoInput3D(*scene, hovered, pos, available);
					RenderGizmo3D(*scene, drawList, pos, available);
				}
				drawList->AddText(
					ImVec2(pos.x + 12.0f, pos.y + 10.0f),
					IM_COL32(225, 230, 238, 230),
					"Right-drag: orbit   Ctrl+right/middle-drag: pan   Wheel: zoom");
				drawList->AddText(
					ImVec2(pos.x + 12.0f, pos.y + 28.0f),
					IM_COL32(170, 180, 195, 220),
					"Mesh Cube and 3D gizmos are supported; other models are not available yet");
			}
			ImGui::Dummy(available);
		}

	private:
		static constexpr float CameraIconSize = 24.0f;
		static constexpr float Camera3DIconSize = 36.0f;

		void DrawCameraIcon(ImDrawList* drawList, const ImVec2& center,
			bool is3D, bool enabled, bool isCurrent) const
		{
			if (!cameraIconTexture || cameraIconTexture->GetID() == 0)
				return;

			const ImU32 color = is3D
				? IM_COL32(255, 183, 92, enabled ? (isCurrent ? 255 : 200) : 100)
				: IM_COL32(100, 190, 255, enabled ? (isCurrent ? 255 : 200) : 100);
			const float iconSize = is3D ? Camera3DIconSize : CameraIconSize;
			const ImVec2 halfSize(iconSize * 0.5f, iconSize * 0.5f);
			drawList->AddCircle(center, iconSize * 0.52f,
				IM_COL32(18, 22, 29, 220), 0, isCurrent ? 2.0f : 1.0f);
			drawList->AddImage((ImTextureID)cameraIconTexture->GetID(),
				ImVec2(center.x - halfSize.x, center.y - halfSize.y),
				ImVec2(center.x + halfSize.x, center.y + halfSize.y),
				ImVec2(0, 0), ImVec2(1, 1), color);
		}

		void RenderCameraIcons2D(
			const std::vector<std::unique_ptr<KE::GameObject>>& objects,
			ImDrawList* drawList, const ImVec2& viewportPos,
			const ImVec2& viewportSize, float centerX, float centerY,
			float currentZoom) const
		{
			for (const auto& object : objects)
			{
				if (!object->IsActive())
					continue;

				const glm::vec4 worldPosition = GetWorldTransform(*object) *
					glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
				const ImVec2 screenPosition = WorldToScreen(worldPosition,
					viewportPos, viewportSize, centerX, centerY, currentZoom);

				if (const auto* camera = object->GetComponent<KE::Camera2DComponent>())
					DrawCameraIcon(drawList, screenPosition, false,
						camera->IsEnabled(), camera->IsCurrent());

				RenderCameraIcons2D(object->GetChildren(), drawList, viewportPos,
					viewportSize, centerX, centerY, currentZoom);
			}
		}

		void RenderCameraIcons3D(
			const std::vector<std::unique_ptr<KE::GameObject>>& objects,
			ImDrawList* drawList, const ImVec2& viewportPos,
			const ImVec2& viewportSize, const glm::mat4& viewProjection) const
		{
			for (const auto& object : objects)
			{
				if (!object->IsActive())
					continue;

				const glm::vec4 worldPosition = GetWorldTransform(*object) *
					glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
				ImVec2 screenPosition;
				if (ProjectWorldPosition3D(glm::vec3(worldPosition),
					viewProjection, viewportPos, viewportSize, screenPosition))
				{
					if (const auto* camera = object->GetComponent<KE::Camera2DComponent>())
						DrawCameraIcon(drawList, screenPosition, false,
							camera->IsEnabled(), camera->IsCurrent());
					if (const auto* camera = object->GetComponent<KE::Camera3DComponent>())
						DrawCameraIcon(drawList, screenPosition, true,
							camera->IsEnabled(), camera->IsCurrent());
				}

				RenderCameraIcons3D(object->GetChildren(), drawList, viewportPos,
					viewportSize, viewProjection);
			}
		}

		void RenderToolbar(bool isEditingScene, KE::Scene* scene)
		{
			ImGui::BeginDisabled(!isEditingScene || !scene);
			RenderToolButton("##SelectTool", GizmoMode::Select, "Select (Q)");
			ImGui::SameLine(0.0f, 2.0f);
			RenderToolButton("##TranslateTool", GizmoMode::Translate, "Move (W)");
			ImGui::SameLine(0.0f, 2.0f);
			RenderToolButton("##RotateTool", GizmoMode::Rotate, "Rotate (E)");
			ImGui::SameLine(0.0f, 2.0f);
			RenderToolButton("##ScaleTool", GizmoMode::Scale, "Scale (R)");
			ImGui::EndDisabled();
			ImGui::SameLine();
			ImGui::SetNextItemWidth(110.0f);
			const char* sceneModes[] = { "2D", "3D", "Hybrid" };
			const KE::SceneMode mode = scene
				? scene->GetMode() : KE::SceneMode::TwoD;
			const char* modeLabel = sceneModes[static_cast<int>(mode)];
			ImGui::BeginDisabled(!isEditingScene || !scene);
			if (ImGui::BeginCombo("##SceneMode", modeLabel))
			{
				for (int index = 0; index < IM_ARRAYSIZE(sceneModes); ++index)
				{
					const bool selected = static_cast<int>(mode) == index;
					if (ImGui::Selectable(sceneModes[index], selected) && scene)
						scene->SetMode(static_cast<KE::SceneMode>(index));
					if (selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
			ImGui::EndDisabled();
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("Scene view mode: 2D, 3D perspective, or Hybrid");
			ImGui::Separator();
		}

		void RenderToolButton(const char* id, GizmoMode mode, const char* tooltip)
		{
			const bool selected = activeTool == mode;
			if (selected)
			{
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.42f, 0.72f, 1.0f));
				ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.50f, 0.82f, 1.0f));
				ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.35f, 0.64f, 1.0f));
			}

			ImGui::Button(id, ImVec2(27.0f, 24.0f));
			const ImVec2 buttonMin = ImGui::GetItemRectMin();
			const ImVec2 buttonMax = ImGui::GetItemRectMax();
			DrawToolIcon(ImGui::GetWindowDrawList(), mode,
				ImVec2((buttonMin.x + buttonMax.x) * 0.5f,
					(buttonMin.y + buttonMax.y) * 0.5f));
			if (ImGui::IsItemClicked(ImGuiMouseButton_Left))
			{
				activeTool = mode;
				activeDrag = DragHandle::None;
			}
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("%s", tooltip);

			if (selected)
				ImGui::PopStyleColor(3);
		}

		static void DrawToolIcon(ImDrawList* drawList, GizmoMode mode, const ImVec2& center)
		{
			const ImU32 foreground = IM_COL32(235, 238, 242, 255);
			const ImU32 axisX = IM_COL32(238, 89, 84, 255);
			const ImU32 axisY = IM_COL32(103, 210, 126, 255);
			switch (mode)
			{
			case GizmoMode::Select:
				drawList->AddTriangleFilled(
					ImVec2(center.x - 5.0f, center.y - 7.0f),
					ImVec2(center.x + 5.0f, center.y + 2.0f),
					ImVec2(center.x - 1.0f, center.y + 2.0f),
					foreground);
				drawList->AddLine(ImVec2(center.x - 1.0f, center.y + 1.0f),
					ImVec2(center.x + 3.0f, center.y + 7.0f), foreground, 2.0f);
				break;
			case GizmoMode::Translate:
				drawList->AddLine(ImVec2(center.x - 7.0f, center.y),
					ImVec2(center.x + 7.0f, center.y), axisX, 2.0f);
				drawList->AddLine(ImVec2(center.x, center.y + 7.0f),
					ImVec2(center.x, center.y - 7.0f), axisY, 2.0f);
				drawList->AddTriangleFilled(ImVec2(center.x + 8.0f, center.y),
					ImVec2(center.x + 3.0f, center.y - 3.0f),
					ImVec2(center.x + 3.0f, center.y + 3.0f), axisX);
				drawList->AddTriangleFilled(ImVec2(center.x, center.y - 8.0f),
					ImVec2(center.x - 3.0f, center.y - 3.0f),
					ImVec2(center.x + 3.0f, center.y - 3.0f), axisY);
				break;
			case GizmoMode::Rotate:
				drawList->PathArcTo(center, 7.0f, -2.7f, 2.2f, 20);
				drawList->PathStroke(foreground, 0, 2.0f);
				drawList->AddTriangleFilled(ImVec2(center.x - 5.5f, center.y - 4.5f),
					ImVec2(center.x - 1.0f, center.y - 5.5f),
					ImVec2(center.x - 3.0f, center.y - 1.5f), foreground);
				break;
			case GizmoMode::Scale:
				drawList->AddRect(ImVec2(center.x - 6.0f, center.y - 6.0f),
					ImVec2(center.x + 6.0f, center.y + 6.0f), foreground, 0.0f, 0, 2.0f);
				drawList->AddLine(ImVec2(center.x - 4.0f, center.y + 4.0f),
					ImVec2(center.x + 4.0f, center.y - 4.0f), foreground, 1.5f);
				break;
			}
		}

		void HandleToolShortcuts(bool isEditingScene)
		{
			if (!isEditingScene || !ImGui::IsWindowFocused() || ImGui::GetIO().WantTextInput)
				return;

			if (ImGui::IsKeyPressed(ImGuiKey_Q, false))
				activeTool = GizmoMode::Select;
			else if (ImGui::IsKeyPressed(ImGuiKey_W, false))
				activeTool = GizmoMode::Translate;
			else if (ImGui::IsKeyPressed(ImGuiKey_E, false))
				activeTool = GizmoMode::Rotate;
			else if (ImGui::IsKeyPressed(ImGuiKey_R, false))
				activeTool = GizmoMode::Scale;
		}

		void HandleGizmoInput(KE::Scene& scene, bool hovered,
			const ImVec2& viewportPos, const ImVec2& viewportSize,
			float centerX, float centerY, float currentZoom)
		{
			ImGuiIO& io = ImGui::GetIO();
			if (activeDrag != DragHandle::None)
			{
				if (dragIs3D)
				{
					CancelDrag();
					return;
				}
				if (dragScene != &scene || !scene.FindObject(dragObjectId))
				{
					CancelDrag();
					return;
				}
				if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
				{
					CancelDrag();
					return;
				}

				KE::GameObject* object = scene.FindObject(dragObjectId);
				if (!object)
				{
					CancelDrag();
					return;
				}
				UpdateTransformDrag(*object, io.MousePos);
				return;
			}

			if (!hovered || !ImGui::IsMouseClicked(ImGuiMouseButton_Left))
				return;

			const ImVec2 mouse = io.MousePos;
			if (activeTool == GizmoMode::Select)
			{
				selectedSceneObjectId = FindObjectAtMouse(scene, mouse, viewportPos,
					viewportSize, centerX, centerY, currentZoom);
				return;
			}

			KE::GameObject* object = scene.FindObject(selectedSceneObjectId);
			if (!object || !object->GetTransform().IsEnabled())
				return;

			const ImVec2 gizmoCenter = GetGizmoCenter(*object, viewportPos,
				viewportSize, centerX, centerY, currentZoom);
			const DragHandle handle = HitTestGizmo(mouse, gizmoCenter, *object);
			if (handle != DragHandle::None)
				BeginTransformDrag(scene, *object, handle, mouse, gizmoCenter,
					viewportSize, currentZoom);
		}

		bool BeginTransformDrag(KE::Scene& scene, KE::GameObject& object,
			DragHandle handle, const ImVec2& mouse, const ImVec2& gizmoCenter,
			const ImVec2& viewportSize, float currentZoom)
		{
			const KE::GameObject* parent = object.GetParent();
			const glm::mat4 parentTransform = parent
				? GetWorldTransform(*parent)
				: glm::mat4(1.0f);
			const float determinant = glm::determinant(parentTransform);
			if (!std::isfinite(determinant) || std::abs(determinant) < 0.000001f)
				return false;

			KE::Transform& transform = object.GetTransform();
			dragStartParentInverse = glm::inverse(parentTransform);
			dragStartRotation = transform.rotation;
			dragStartScale = transform.scale;
			dragStartWorldPosition = glm::vec3(
				GetWorldTransform(object) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
			dragStartMouse = mouse;
			dragCenter = gizmoCenter;
			dragScaleAxis = GetScreenAxis(object, handle == DragHandle::ScaleX);
			dragLastAngle = GetScreenAngle(mouse, gizmoCenter);
			dragAccumulatedAngle = 0.0f;
			dragPixelsPerWorldUnit = viewportSize.y / (BaseViewHeight / currentZoom);
			dragIs3D = false;
			dragObjectId = object.GetId();
			dragScene = &scene;
			activeDrag = handle;
			return true;
		}

		void UpdateTransformDrag(KE::GameObject& object, const ImVec2& mouse)
		{
			KE::Transform& transform = object.GetTransform();
			const glm::vec3 previousPosition = transform.position;
			const glm::vec3 previousRotation = transform.rotation;
			const glm::vec3 previousScale = transform.scale;
			if (dragPixelsPerWorldUnit <= 0.0f)
				return;

			switch (activeDrag)
			{
			case DragHandle::TranslateX:
			case DragHandle::TranslateY:
			case DragHandle::TranslateXY:
			{
				glm::vec3 worldPosition = dragStartWorldPosition;
				const float deltaX = (mouse.x - dragStartMouse.x) / dragPixelsPerWorldUnit;
				const float deltaY = -(mouse.y - dragStartMouse.y) / dragPixelsPerWorldUnit;
				if (activeDrag != DragHandle::TranslateY)
					worldPosition.x += deltaX;
				if (activeDrag != DragHandle::TranslateX)
					worldPosition.y += deltaY;
				const glm::vec4 localPosition = dragStartParentInverse *
					glm::vec4(worldPosition, 1.0f);
				if (std::abs(localPosition.w) > 0.000001f)
					transform.position = glm::vec3(localPosition) / localPosition.w;
				break;
			}
			case DragHandle::Rotate:
			{
				const float angle = GetScreenAngle(mouse, dragCenter);
				dragAccumulatedAngle += NormalizeDegrees(angle - dragLastAngle);
				dragLastAngle = angle;
				transform.rotation.z = dragStartRotation.z + dragAccumulatedAngle;
				break;
			}
			case DragHandle::ScaleX:
				transform.scale.x = dragStartScale.x +
					((mouse.x - dragStartMouse.x) * dragScaleAxis.x +
						(mouse.y - dragStartMouse.y) * dragScaleAxis.y) / 50.0f;
				break;
			case DragHandle::ScaleY:
				transform.scale.y = dragStartScale.y +
					((mouse.x - dragStartMouse.x) * dragScaleAxis.x +
						(mouse.y - dragStartMouse.y) * dragScaleAxis.y) / 50.0f;
				break;
			case DragHandle::ScaleXY:
			{
				const float scaleDelta = ((mouse.x - dragStartMouse.x) -
					(mouse.y - dragStartMouse.y)) / 100.0f;
				transform.scale.x = dragStartScale.x + scaleDelta;
				transform.scale.y = dragStartScale.y + scaleDelta;
				break;
			}
			case DragHandle::TranslateZ:
			case DragHandle::RotateX:
			case DragHandle::RotateY:
			case DragHandle::RotateZ:
			case DragHandle::ScaleZ:
			case DragHandle::None:
				return;
			}

			if (VectorChanged(previousPosition, transform.position) ||
				VectorChanged(previousRotation, transform.rotation) ||
				VectorChanged(previousScale, transform.scale))
			{
				KE::Scene* scene = object.GetScene();
				if (scene)
					scene->MarkDirty();
			}
		}

		void RenderGizmo(KE::Scene& scene, ImDrawList* drawList,
			const ImVec2& viewportPos, const ImVec2& viewportSize,
			float centerX, float centerY, float currentZoom)
		{
			KE::GameObject* object = scene.FindObject(selectedSceneObjectId);
			if (!object)
			{
				selectedSceneObjectId = 0;
				return;
			}

			const ImVec2 viewportMax(viewportPos.x + viewportSize.x,
				viewportPos.y + viewportSize.y);
			drawList->PushClipRect(viewportPos, viewportMax, true);
			if (activeTool == GizmoMode::Select)
			{
				RenderSelectionOutline(*object, drawList, viewportPos, viewportSize,
					centerX, centerY, currentZoom);
				drawList->PopClipRect();
				return;
			}
			if (!object->GetTransform().IsEnabled())
			{
				drawList->PopClipRect();
				return;
			}

			const ImVec2 center = GetGizmoCenter(*object, viewportPos,
				viewportSize, centerX, centerY, currentZoom);
			const ImU32 axisX = IM_COL32(238, 89, 84, 255);
			const ImU32 axisY = IM_COL32(103, 210, 126, 255);
			const ImU32 neutral = IM_COL32(245, 245, 245, 255);
			if (activeTool == GizmoMode::Translate)
			{
				DrawArrow(drawList, center, ImVec2(center.x + 58.0f, center.y), axisX, 3.0f);
				DrawArrow(drawList, center, ImVec2(center.x, center.y - 58.0f), axisY, 3.0f);
				drawList->AddCircleFilled(center, 6.0f, neutral);
				drawList->AddCircle(center, 7.0f, IM_COL32(35, 38, 43, 255), 0, 1.5f);
			}
			else if (activeTool == GizmoMode::Rotate)
			{
				drawList->AddCircle(center, 43.0f, neutral, 48, 2.5f);
				drawList->AddCircleFilled(center, 4.0f, neutral);
			}
			else if (activeTool == GizmoMode::Scale)
			{
				const ImVec2 scaleXAxis = GetScreenAxis(*object, true);
				const ImVec2 scaleYAxis = GetScreenAxis(*object, false);
				DrawScaleAxis(drawList, center,
					ImVec2(center.x + scaleXAxis.x * 58.0f,
						center.y + scaleXAxis.y * 58.0f), axisX);
				DrawScaleAxis(drawList, center,
					ImVec2(center.x + scaleYAxis.x * 58.0f,
						center.y + scaleYAxis.y * 58.0f), axisY);
				drawList->AddRectFilled(ImVec2(center.x - 5.0f, center.y - 5.0f),
					ImVec2(center.x + 5.0f, center.y + 5.0f), neutral);
			}
			drawList->PopClipRect();
		}

		void HandleGizmoInput3D(KE::Scene& scene, bool hovered,
			const ImVec2& viewportPos, const ImVec2& viewportSize)
		{
			ImGuiIO& io = ImGui::GetIO();
			if (activeDrag != DragHandle::None)
			{
				if (!dragIs3D || dragScene != &scene ||
					!scene.FindObject(dragObjectId) ||
					!ImGui::IsMouseDown(ImGuiMouseButton_Left))
				{
					CancelDrag();
					return;
				}
				UpdateTransformDrag3D(*scene.FindObject(dragObjectId), io.MousePos,
					viewportPos, viewportSize);
				return;
			}

			if (!hovered || !ImGui::IsMouseClicked(ImGuiMouseButton_Left))
				return;

			if (activeTool == GizmoMode::Select)
			{
				selectedSceneObjectId = FindObjectAtMouse3D(
					scene, io.MousePos, viewportPos, viewportSize);
				return;
			}

			KE::GameObject* object = scene.FindObject(selectedSceneObjectId);
			if (object && object->GetTransform().IsEnabled())
			{
				const glm::vec3 worldPosition(GetWorldTransform(*object) *
					glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
				const DragHandle handle = HitTestGizmo3D(
					io.MousePos, worldPosition, *object, viewportPos, viewportSize);
				if (handle != DragHandle::None &&
					BeginTransformDrag3D(scene, *object, handle, io.MousePos,
						viewportPos, viewportSize))
					return;
			}

			const KE::ObjectId clickedObject = FindObjectAtMouse3D(
				scene, io.MousePos, viewportPos, viewportSize);
			if (clickedObject != 0)
				selectedSceneObjectId = clickedObject;
		}

		bool BeginTransformDrag3D(KE::Scene& scene, KE::GameObject& object,
			DragHandle handle, const ImVec2& mouse, const ImVec2& viewportPos,
			const ImVec2& viewportSize)
		{
			const KE::GameObject* parent = object.GetParent();
			const glm::mat4 parentTransform = parent
				? GetWorldTransform(*parent)
				: glm::mat4(1.0f);
			const float determinant = glm::determinant(parentTransform);
			if (!std::isfinite(determinant) || std::abs(determinant) < 0.000001f)
				return false;

			KE::Transform& transform = object.GetTransform();
			const glm::mat4 worldTransform = GetWorldTransform(object);
			const glm::vec3 worldPosition(worldTransform *
				glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
			const std::array<glm::vec3, 3> axes = GetLocalAxes(object);
			const int axisIndex = handle == DragHandle::TranslateX ||
				handle == DragHandle::ScaleX || handle == DragHandle::RotateX ? 0 :
				handle == DragHandle::TranslateY || handle == DragHandle::ScaleY ||
				handle == DragHandle::RotateY ? 1 : 2;
			glm::vec3 rayOrigin;
			glm::vec3 rayDirection;
			if (!TryGetWorldRay3D(mouse, viewportPos, viewportSize,
				rayOrigin, rayDirection))
				return false;

			dragStartParentInverse = glm::inverse(parentTransform);
			dragStartRotation = transform.rotation;
			dragStartScale = transform.scale;
			dragStartWorldPosition = worldPosition;
			dragStartMouse = mouse;
			dragAxisWorld = axes[axisIndex];
			dragAxisIndex = axisIndex;
			dragWorldLength = GetGizmoWorldLength();
			dragRotationUsesScreen = false;
			dragRotationScreenSign = 1.0f;
			if (IsRotateHandle(handle))
			{
				glm::vec3 intersection;
				if (TryIntersectRayPlane(rayOrigin, rayDirection, worldPosition,
					dragAxisWorld, intersection))
				{
					dragRotationStartVector = intersection - worldPosition;
					dragRotationStartVector -= glm::dot(
						dragRotationStartVector, dragAxisWorld) * dragAxisWorld;
					dragRotationUsesScreen =
						!TryNormalize(dragRotationStartVector);
				}
				else
					dragRotationUsesScreen = true;

				ImVec2 centerScreen;
				ProjectWorldPosition3D(worldPosition,
					GetEditorViewProjection(viewportSize), viewportPos,
					viewportSize, centerScreen);
				dragCenter = centerScreen;
				dragLastAngle = GetScreenAngle(mouse, centerScreen);
				dragAccumulatedAngle = 0.0f;
				const glm::vec3 cameraDirection =
					GetEditorCameraPosition() - worldPosition;
				dragRotationScreenSign =
					glm::dot(dragAxisWorld, cameraDirection) >= 0.0f ? 1.0f : -1.0f;
			}
			else if (!TryGetAxisParameter(rayOrigin, rayDirection,
				worldPosition, dragAxisWorld, dragStartAxisParameter))
				return false;

			dragObjectId = object.GetId();
			dragScene = &scene;
			dragIs3D = true;
			activeDrag = handle;
			return true;
		}

		void UpdateTransformDrag3D(KE::GameObject& object, const ImVec2& mouse,
			const ImVec2& viewportPos, const ImVec2& viewportSize)
		{
			KE::Transform& transform = object.GetTransform();
			const glm::vec3 previousPosition = transform.position;
			const glm::vec3 previousRotation = transform.rotation;
			const glm::vec3 previousScale = transform.scale;
			if (IsRotateHandle(activeDrag))
			{
				float angleDegrees = 0.0f;
				if (!dragRotationUsesScreen)
				{
					glm::vec3 rayOrigin;
					glm::vec3 rayDirection;
					glm::vec3 intersection;
					if (TryGetWorldRay3D(mouse, viewportPos, viewportSize,
						rayOrigin, rayDirection) &&
						TryIntersectRayPlane(rayOrigin, rayDirection,
							dragStartWorldPosition, dragAxisWorld, intersection))
					{
						glm::vec3 currentVector = intersection - dragStartWorldPosition;
						currentVector -= glm::dot(
							currentVector, dragAxisWorld) * dragAxisWorld;
						if (!TryNormalize(currentVector))
							return;
						const float sine = glm::dot(glm::cross(
							dragRotationStartVector, currentVector), dragAxisWorld);
						const float cosine = glm::dot(
							dragRotationStartVector, currentVector);
						angleDegrees = glm::degrees(std::atan2(sine, cosine));
					}
					else
						return;
				}
				else
				{
					const float angle = GetScreenAngle(mouse, dragCenter);
					dragAccumulatedAngle += NormalizeDegrees(angle - dragLastAngle) *
						dragRotationScreenSign;
					dragLastAngle = angle;
					angleDegrees = dragAccumulatedAngle;
				}

				glm::mat4 startRotation(1.0f);
				startRotation = glm::rotate(startRotation,
					glm::radians(dragStartRotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
				startRotation = glm::rotate(startRotation,
					glm::radians(dragStartRotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
				startRotation = glm::rotate(startRotation,
					glm::radians(dragStartRotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
				glm::vec3 localAxis(0.0f);
				localAxis[dragAxisIndex] = 1.0f;
				const glm::mat3 resultRotation(startRotation *
					glm::rotate(glm::mat4(1.0f), glm::radians(angleDegrees), localAxis));
				const float sineY = std::clamp(resultRotation[2][0], -1.0f, 1.0f);
				const float rotationY = std::asin(sineY);
				if (std::abs(std::cos(rotationY)) > 0.0001f)
				{
					transform.rotation.x = glm::degrees(std::atan2(
						-resultRotation[2][1], resultRotation[2][2]));
					transform.rotation.y = glm::degrees(rotationY);
					transform.rotation.z = glm::degrees(std::atan2(
						-resultRotation[1][0], resultRotation[0][0]));
				}
				else
				{
					const float combinedRotation = std::atan2(
						resultRotation[1][2], resultRotation[1][1]);
					const float adjustedX = combinedRotation +
						(sineY < 0.0f
							? glm::radians(dragStartRotation.z)
							: -glm::radians(dragStartRotation.z));
					transform.rotation.x = glm::degrees(adjustedX);
					transform.rotation.y = glm::degrees(rotationY);
					transform.rotation.z = dragStartRotation.z;
				}
			}
			else
			{
				glm::vec3 rayOrigin;
				glm::vec3 rayDirection;
				float axisParameter = dragStartAxisParameter;
				if (!TryGetWorldRay3D(mouse, viewportPos, viewportSize,
					rayOrigin, rayDirection) ||
					!TryGetAxisParameter(rayOrigin, rayDirection,
						dragStartWorldPosition, dragAxisWorld, axisParameter))
					return;

				const float axisDelta = axisParameter - dragStartAxisParameter;
				if (IsTranslateHandle(activeDrag))
				{
					const glm::vec3 worldPosition = dragStartWorldPosition +
						dragAxisWorld * axisDelta;
					const glm::vec4 localPosition = dragStartParentInverse *
						glm::vec4(worldPosition, 1.0f);
					if (std::abs(localPosition.w) > 0.000001f)
						transform.position = glm::vec3(localPosition) / localPosition.w;
				}
				else if (IsScaleHandle(activeDrag))
				{
					const float scaleFactor = std::max(
						0.001f, 1.0f + axisDelta / dragWorldLength);
					transform.scale[dragAxisIndex] =
						dragStartScale[dragAxisIndex] * scaleFactor;
				}
			}

			if (VectorChanged(previousPosition, transform.position) ||
				VectorChanged(previousRotation, transform.rotation) ||
				VectorChanged(previousScale, transform.scale))
			{
				KE::Scene* scene = object.GetScene();
				if (scene)
					scene->MarkDirty();
			}
		}

		DragHandle HitTestGizmo3D(const ImVec2& mouse,
			const glm::vec3& worldPosition, const KE::GameObject& object,
			const ImVec2& viewportPos, const ImVec2& viewportSize) const
		{
			const glm::mat4 viewProjection = GetEditorViewProjection(viewportSize);
			ImVec2 center;
			if (!ProjectWorldPosition3D(worldPosition, viewProjection,
				viewportPos, viewportSize, center))
				return DragHandle::None;

			const std::array<glm::vec3, 3> axes = GetLocalAxes(object);
			const float worldLength = GetGizmoWorldLength();
			if (activeTool == GizmoMode::Rotate)
			{
				for (int axis = 0; axis < 3; ++axis)
				{
					glm::vec3 firstBasis = axes[(axis + 1) % 3];
					glm::vec3 secondBasis = axes[(axis + 2) % 3];
					if (axis == 1)
						std::swap(firstBasis, secondBasis);
					ImVec2 previous;
					bool hasPrevious = false;
					for (int step = 0; step <= 64; ++step)
					{
						const float angle = 2.0f * Pi *
							static_cast<float>(step) / 64.0f;
						const glm::vec3 point = worldPosition + worldLength *
							(firstBasis * std::cos(angle) +
								secondBasis * std::sin(angle));
						ImVec2 screenPoint;
						if (!ProjectWorldPosition3D(point, viewProjection,
							viewportPos, viewportSize, screenPoint))
						{
							hasPrevious = false;
							continue;
						}
						if (hasPrevious &&
							DistanceToSegment(mouse, previous, screenPoint) <= 8.0f)
							return GetAxisHandle(axis, activeTool);
						previous = screenPoint;
						hasPrevious = true;
					}
				}
				return DragHandle::None;
			}

			for (int axis = 0; axis < 3; ++axis)
			{
				ImVec2 endpoint;
				if (!ProjectWorldPosition3D(
					worldPosition + axes[axis] * worldLength, viewProjection,
					viewportPos, viewportSize, endpoint))
					continue;
				const float distance = activeTool == GizmoMode::Scale
					? Distance(mouse, endpoint)
					: DistanceToSegment(mouse, center, endpoint);
				if (distance <= (activeTool == GizmoMode::Scale ? 11.0f : 8.0f))
					return GetAxisHandle(axis, activeTool);
			}
			return DragHandle::None;
		}

		void RenderGizmo3D(KE::Scene& scene, ImDrawList* drawList,
			const ImVec2& viewportPos, const ImVec2& viewportSize)
		{
			KE::GameObject* object = scene.FindObject(selectedSceneObjectId);
			if (!object)
			{
				selectedSceneObjectId = 0;
				return;
			}

			const ImVec2 viewportMax(
				viewportPos.x + viewportSize.x, viewportPos.y + viewportSize.y);
			drawList->PushClipRect(viewportPos, viewportMax, true);
			if (activeTool == GizmoMode::Select)
			{
				RenderSelectionOutline3D(*object, drawList,
					viewportPos, viewportSize);
				drawList->PopClipRect();
				return;
			}
			if (!object->GetTransform().IsEnabled())
			{
				drawList->PopClipRect();
				return;
			}

			const glm::vec3 worldPosition(GetWorldTransform(*object) *
				glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
			const glm::mat4 viewProjection = GetEditorViewProjection(viewportSize);
			ImVec2 center;
			if (!ProjectWorldPosition3D(worldPosition, viewProjection,
				viewportPos, viewportSize, center))
			{
				drawList->PopClipRect();
				return;
			}
			const std::array<glm::vec3, 3> axes = GetLocalAxes(*object);
			const ImU32 colors[] =
			{
				IM_COL32(238, 89, 84, 255),
				IM_COL32(103, 210, 126, 255),
				IM_COL32(90, 155, 245, 255)
			};
			const float worldLength = GetGizmoWorldLength();
			if (activeTool == GizmoMode::Rotate)
			{
				for (int axis = 0; axis < 3; ++axis)
				{
					glm::vec3 firstBasis = axes[(axis + 1) % 3];
					glm::vec3 secondBasis = axes[(axis + 2) % 3];
					if (axis == 1)
						std::swap(firstBasis, secondBasis);
					ImVec2 previous;
					bool hasPrevious = false;
					for (int step = 0; step <= 64; ++step)
					{
						const float angle = 2.0f * Pi *
							static_cast<float>(step) / 64.0f;
						const glm::vec3 point = worldPosition + worldLength *
							(firstBasis * std::cos(angle) +
								secondBasis * std::sin(angle));
						ImVec2 screenPoint;
						if (!ProjectWorldPosition3D(point, viewProjection,
							viewportPos, viewportSize, screenPoint))
						{
							hasPrevious = false;
							continue;
						}
						if (hasPrevious)
							drawList->AddLine(previous, screenPoint, colors[axis], 2.0f);
						previous = screenPoint;
						hasPrevious = true;
					}
				}
			}
			else
			{
				for (int axis = 0; axis < 3; ++axis)
				{
					ImVec2 endpoint;
					if (!ProjectWorldPosition3D(
						worldPosition + axes[axis] * worldLength,
						viewProjection, viewportPos, viewportSize, endpoint))
						continue;
					if (activeTool == GizmoMode::Translate)
					{
						DrawArrow(drawList, center, endpoint, colors[axis], 2.5f);
					}
					else
					{
						drawList->AddLine(center, endpoint, colors[axis], 2.5f);
						drawList->AddRectFilled(
							ImVec2(endpoint.x - 5.0f, endpoint.y - 5.0f),
							ImVec2(endpoint.x + 5.0f, endpoint.y + 5.0f),
							colors[axis]);
					}
				}
				drawList->AddCircleFilled(center, 4.0f,
					IM_COL32(245, 245, 245, 255));
			}
			drawList->PopClipRect();
		}

		void RenderSelectionOutline3D(KE::GameObject& object,
			ImDrawList* drawList, const ImVec2& viewportPos,
			const ImVec2& viewportSize) const
		{
			const glm::mat4 viewProjection = GetEditorViewProjection(viewportSize);
			const glm::mat4 worldTransform = GetWorldTransform(object);
			const ImU32 color = IM_COL32(255, 220, 95, 255);
			bool rendered = false;

			const KE::MeshComponent* mesh = object.GetComponent<KE::MeshComponent>();
			if (mesh && mesh->IsEnabled())
			{
				ImVec2 corners[8];
				bool allCornersVisible = true;
				for (int index = 0; index < 8; ++index)
				{
					const glm::vec3 localPosition(
						(index & 1) ? 0.5f : -0.5f,
						(index & 2) ? 0.5f : -0.5f,
						(index & 4) ? 0.5f : -0.5f);
					const glm::vec3 worldPosition(worldTransform *
						glm::vec4(localPosition, 1.0f));
					allCornersVisible = ProjectWorldPosition3D(worldPosition,
						viewProjection, viewportPos, viewportSize, corners[index]) &&
						allCornersVisible;
				}
				if (allCornersVisible)
				{
					const int edges[][2] =
					{
						{ 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 },
						{ 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 },
						{ 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 }
					};
					for (const auto& edge : edges)
						drawList->AddLine(corners[edge[0]], corners[edge[1]],
							color, 1.5f);
					rendered = true;
				}
			}

			const KE::SpriteComponent* sprite =
				object.GetComponent<KE::SpriteComponent>();
			if (sprite && sprite->IsEnabled() && !sprite->GetTexturePath().empty())
			{
				const glm::mat4 spriteTransform =
					GetSpriteWorldTransform(object, *sprite);
				ImVec2 corners[4];
				bool allCornersVisible = true;
				const glm::vec3 localCorners[] =
				{
					{ -0.5f, -0.5f, 0.0f }, { 0.5f, -0.5f, 0.0f },
					{ 0.5f, 0.5f, 0.0f }, { -0.5f, 0.5f, 0.0f }
				};
				for (int index = 0; index < 4; ++index)
				{
					const glm::vec3 worldPosition(spriteTransform *
						glm::vec4(localCorners[index], 1.0f));
					allCornersVisible = ProjectWorldPosition3D(worldPosition,
						viewProjection, viewportPos, viewportSize, corners[index]) &&
						allCornersVisible;
				}
				if (allCornersVisible)
				{
					drawList->AddPolyline(corners, 4, color,
						ImDrawFlags_Closed, 1.5f);
					rendered = true;
				}
			}

			if (!rendered)
			{
				const glm::vec3 center(worldTransform *
					glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
				ImVec2 screenPosition;
				if (ProjectWorldPosition3D(center, viewProjection,
					viewportPos, viewportSize, screenPosition))
					drawList->AddCircle(screenPosition, 8.0f, color, 0, 1.5f);
			}
		}

		void RenderSelectionOutline(KE::GameObject& object, ImDrawList* drawList,
			const ImVec2& viewportPos, const ImVec2& viewportSize,
			float centerX, float centerY, float currentZoom)
		{
			const KE::SpriteComponent* sprite = object.GetComponent<KE::SpriteComponent>();
			if (sprite && sprite->IsEnabled() && !sprite->GetTexturePath().empty())
			{
				const glm::mat4 worldTransform = GetSpriteWorldTransform(object, *sprite);
				const ImVec2 corners[] =
				{
					WorldToScreen(worldTransform * glm::vec4(-0.5f, -0.5f, 0.0f, 1.0f),
						viewportPos, viewportSize, centerX, centerY, currentZoom),
					WorldToScreen(worldTransform * glm::vec4(0.5f, -0.5f, 0.0f, 1.0f),
						viewportPos, viewportSize, centerX, centerY, currentZoom),
					WorldToScreen(worldTransform * glm::vec4(0.5f, 0.5f, 0.0f, 1.0f),
						viewportPos, viewportSize, centerX, centerY, currentZoom),
					WorldToScreen(worldTransform * glm::vec4(-0.5f, 0.5f, 0.0f, 1.0f),
						viewportPos, viewportSize, centerX, centerY, currentZoom)
				};
				drawList->AddPolyline(corners, 4, IM_COL32(255, 220, 95, 255),
					ImDrawFlags_Closed, 1.5f);
				return;
			}

			const ImVec2 center = GetGizmoCenter(object, viewportPos,
				viewportSize, centerX, centerY, currentZoom);
			drawList->AddCircle(center, 8.0f, IM_COL32(255, 220, 95, 255), 0, 1.5f);
		}

		DragHandle HitTestGizmo(const ImVec2& mouse, const ImVec2& center,
			const KE::GameObject& object) const
		{
			if (Distance(mouse, center) <= 8.0f)
			{
				if (activeTool == GizmoMode::Translate)
					return DragHandle::TranslateXY;
				if (activeTool == GizmoMode::Scale)
					return DragHandle::ScaleXY;
				return DragHandle::None;
			}

			if (activeTool == GizmoMode::Translate)
			{
				if (DistanceToSegment(mouse, center, ImVec2(center.x + 58.0f, center.y)) <= 9.0f)
					return DragHandle::TranslateX;
				if (DistanceToSegment(mouse, center, ImVec2(center.x, center.y - 58.0f)) <= 9.0f)
					return DragHandle::TranslateY;
			}
			else if (activeTool == GizmoMode::Rotate)
			{
				if (std::abs(Distance(mouse, center) - 43.0f) <= 8.0f)
					return DragHandle::Rotate;
			}
			else if (activeTool == GizmoMode::Scale)
			{
				const ImVec2 scaleXAxis = GetScreenAxis(object, true);
				const ImVec2 scaleYAxis = GetScreenAxis(object, false);
				const ImVec2 xHandle(center.x + scaleXAxis.x * 58.0f,
					center.y + scaleXAxis.y * 58.0f);
				const ImVec2 yHandle(center.x + scaleYAxis.x * 58.0f,
					center.y + scaleYAxis.y * 58.0f);
				if (Distance(mouse, xHandle) <= 10.0f)
					return DragHandle::ScaleX;
				if (Distance(mouse, yHandle) <= 10.0f)
					return DragHandle::ScaleY;
			}
			return DragHandle::None;
		}

		static void DrawArrow(ImDrawList* drawList, const ImVec2& start,
			const ImVec2& end, ImU32 color, float thickness)
		{
			drawList->AddLine(start, end, color, thickness);
			const float dx = end.x - start.x;
			const float dy = end.y - start.y;
			const float length = std::sqrt(dx * dx + dy * dy);
			if (length <= 0.0f)
				return;
			const ImVec2 direction(dx / length, dy / length);
			const ImVec2 perpendicular(-direction.y, direction.x);
			const ImVec2 base(end.x - direction.x * 11.0f, end.y - direction.y * 11.0f);
			drawList->AddTriangleFilled(end,
				ImVec2(base.x + perpendicular.x * 5.0f, base.y + perpendicular.y * 5.0f),
				ImVec2(base.x - perpendicular.x * 5.0f, base.y - perpendicular.y * 5.0f),
				color);
		}

		static void DrawScaleAxis(ImDrawList* drawList, const ImVec2& center,
			const ImVec2& end, ImU32 color)
		{
			drawList->AddLine(center, end, color, 2.0f);
			drawList->AddRectFilled(ImVec2(end.x - 5.0f, end.y - 5.0f),
				ImVec2(end.x + 5.0f, end.y + 5.0f), color);
		}

		static float Distance(const ImVec2& a, const ImVec2& b)
		{
			const float dx = a.x - b.x;
			const float dy = a.y - b.y;
			return std::sqrt(dx * dx + dy * dy);
		}

		static float DistanceToSegment(const ImVec2& point, const ImVec2& start,
			const ImVec2& end)
		{
			const float dx = end.x - start.x;
			const float dy = end.y - start.y;
			const float lengthSquared = dx * dx + dy * dy;
			if (lengthSquared <= 0.0f)
				return Distance(point, start);
			const float amount = std::clamp(((point.x - start.x) * dx +
				(point.y - start.y) * dy) / lengthSquared, 0.0f, 1.0f);
			return Distance(point, ImVec2(start.x + amount * dx, start.y + amount * dy));
		}

		static float GetScreenAngle(const ImVec2& point, const ImVec2& center)
		{
			return std::atan2(center.y - point.y, point.x - center.x) * 180.0f / Pi;
		}

		static float NormalizeDegrees(float degrees)
		{
			while (degrees > 180.0f)
				degrees -= 360.0f;
			while (degrees < -180.0f)
				degrees += 360.0f;
			return degrees;
		}

		static glm::mat4 GetWorldTransform(const KE::GameObject& object)
		{
			const KE::GameObject* parent = object.GetParent();
			const glm::mat4 parentTransform = parent
				? GetWorldTransform(*parent)
				: glm::mat4(1.0f);
			const KE::Transform& transform = object.GetTransform();
			return parentTransform * (transform.IsEnabled()
				? transform.GetLocalMatrix()
				: glm::mat4(1.0f));
		}

		static glm::mat4 GetSpriteWorldTransform(const KE::GameObject& object,
			const KE::SpriteComponent& sprite)
		{
			const glm::vec2 size = sprite.GetSpriteSize();
			return GetWorldTransform(object) *
				glm::scale(glm::mat4(1.0f), glm::vec3(size.x, size.y, 1.0f));
		}

		static ImVec2 GetScreenAxis(const KE::GameObject& object, bool xAxis)
		{
			const glm::vec4 localAxis = xAxis
				? glm::vec4(1.0f, 0.0f, 0.0f, 0.0f)
				: glm::vec4(0.0f, 1.0f, 0.0f, 0.0f);
			const glm::vec4 worldAxis = GetWorldTransform(object) * localAxis;
			const float length = std::sqrt(worldAxis.x * worldAxis.x +
				worldAxis.y * worldAxis.y);
			if (length <= 0.000001f)
				return xAxis ? ImVec2(1.0f, 0.0f) : ImVec2(0.0f, -1.0f);
			return ImVec2(worldAxis.x / length, -worldAxis.y / length);
		}

		static bool VectorChanged(const glm::vec3& a, const glm::vec3& b)
		{
			return a.x != b.x || a.y != b.y || a.z != b.z;
		}

		static ImVec2 WorldToScreen(const glm::vec4& worldPosition,
			const ImVec2& viewportPos, const ImVec2& viewportSize,
			float centerX, float centerY, float currentZoom)
		{
			const float viewHeight = BaseViewHeight / currentZoom;
			const float aspect = viewportSize.x / viewportSize.y;
			const float halfHeight = viewHeight * 0.5f;
			const float halfWidth = halfHeight * aspect;
			const float worldX = worldPosition.x / worldPosition.w;
			const float worldY = worldPosition.y / worldPosition.w;
			return ImVec2(
				viewportPos.x + (worldX - (centerX - halfWidth)) / (2.0f * halfWidth) * viewportSize.x,
				viewportPos.y + ((centerY + halfHeight) - worldY) / (2.0f * halfHeight) * viewportSize.y);
		}

		static ImVec2 GetGizmoCenter(const KE::GameObject& object,
			const ImVec2& viewportPos, const ImVec2& viewportSize,
			float centerX, float centerY, float currentZoom)
		{
			return WorldToScreen(GetWorldTransform(object) *
				glm::vec4(0.0f, 0.0f, 0.0f, 1.0f), viewportPos, viewportSize,
				centerX, centerY, currentZoom);
		}

		glm::mat4 GetEditorViewProjection(const ImVec2& viewportSize) const
		{
			const glm::mat4 projection = glm::perspective(
				glm::radians(60.0f), viewportSize.x / viewportSize.y,
				0.01f, 10000.0f);
			const glm::mat4 view = glm::lookAt(
				GetEditorCameraPosition(), editorCameraTarget,
				glm::vec3(0.0f, 1.0f, 0.0f));
			return projection * view;
		}

		static bool ProjectWorldPosition3D(const glm::vec3& worldPosition,
			const glm::mat4& viewProjection, const ImVec2& viewportPos,
			const ImVec2& viewportSize, ImVec2& screenPosition)
		{
			const glm::vec4 clipPosition =
				viewProjection * glm::vec4(worldPosition, 1.0f);
			if (!std::isfinite(clipPosition.w) || clipPosition.w <= 0.00001f)
				return false;

			const float x = clipPosition.x / clipPosition.w;
			const float y = clipPosition.y / clipPosition.w;
			if (!std::isfinite(x) || !std::isfinite(y))
				return false;
			screenPosition = ImVec2(
				viewportPos.x + (x + 1.0f) * 0.5f * viewportSize.x,
				viewportPos.y + (1.0f - y) * 0.5f * viewportSize.y);
			return true;
		}

		bool TryGetWorldRay3D(const ImVec2& mouse, const ImVec2& viewportPos,
			const ImVec2& viewportSize, glm::vec3& rayOrigin,
			glm::vec3& rayDirection) const
		{
			const glm::mat4 viewProjection = GetEditorViewProjection(viewportSize);
			const float determinant = glm::determinant(viewProjection);
			if (!std::isfinite(determinant) || std::abs(determinant) < 0.000001f)
				return false;

			const float x = ((mouse.x - viewportPos.x) / viewportSize.x) * 2.0f - 1.0f;
			const float y = 1.0f - ((mouse.y - viewportPos.y) / viewportSize.y) * 2.0f;
			const glm::mat4 inverseViewProjection = glm::inverse(viewProjection);
			glm::vec4 farPoint = inverseViewProjection * glm::vec4(x, y, 1.0f, 1.0f);
			if (!std::isfinite(farPoint.w) || std::abs(farPoint.w) < 0.000001f)
				return false;
			farPoint /= farPoint.w;
			rayOrigin = GetEditorCameraPosition();
			rayDirection = glm::vec3(farPoint) - rayOrigin;
			const float directionLength = glm::length(rayDirection);
			if (!std::isfinite(directionLength) || directionLength < 0.000001f)
				return false;
			rayDirection /= directionLength;
			return true;
		}

		static bool TryNormalize(glm::vec3& vector)
		{
			const float length = glm::length(vector);
			if (!std::isfinite(length) || length < 0.000001f)
				return false;
			vector /= length;
			return true;
		}

		static std::array<glm::vec3, 3> GetLocalAxes(const KE::GameObject& object)
		{
			const glm::mat3 worldTransform(GetWorldTransform(object));
			std::array<glm::vec3, 3> axes =
			{
				glm::vec3(worldTransform[0]),
				glm::vec3(worldTransform[1]),
				glm::vec3(worldTransform[2])
			};
			if (!TryNormalize(axes[0]))
				axes[0] = glm::vec3(1.0f, 0.0f, 0.0f);
			axes[1] -= glm::dot(axes[1], axes[0]) * axes[0];
			if (!TryNormalize(axes[1]))
			{
				axes[1] = glm::cross(glm::vec3(0.0f, 0.0f, 1.0f), axes[0]);
				if (!TryNormalize(axes[1]))
					axes[1] = glm::vec3(0.0f, 1.0f, 0.0f);
			}
			const glm::vec3 originalZ = axes[2];
			axes[2] = glm::normalize(glm::cross(axes[0], axes[1]));
			if (glm::dot(axes[2], originalZ) < 0.0f)
				axes[2] = -axes[2];
			return axes;
		}

		float GetGizmoWorldLength() const
		{
			return std::max(0.05f, editorCameraDistance * 0.12f);
		}

		static bool TryGetAxisParameter(const glm::vec3& rayOrigin,
			const glm::vec3& rayDirection, const glm::vec3& axisOrigin,
			const glm::vec3& axisDirection, float& axisParameter)
		{
			const glm::vec3 offset = rayOrigin - axisOrigin;
			const float directionDot = glm::dot(rayDirection, axisDirection);
			const float rayOffset = glm::dot(rayDirection, offset);
			const float axisOffset = glm::dot(axisDirection, offset);
			const float denominator = 1.0f - directionDot * directionDot;
			if (std::abs(denominator) < 0.0001f)
				return false;
			axisParameter = (axisOffset - directionDot * rayOffset) / denominator;
			return std::isfinite(axisParameter);
		}

		static bool TryIntersectRayPlane(const glm::vec3& rayOrigin,
			const glm::vec3& rayDirection, const glm::vec3& planePoint,
			const glm::vec3& planeNormal, glm::vec3& intersection)
		{
			const float denominator = glm::dot(rayDirection, planeNormal);
			if (std::abs(denominator) < 0.0001f)
				return false;
			const float distance = glm::dot(planePoint - rayOrigin, planeNormal) /
				denominator;
			if (!std::isfinite(distance) || distance < 0.0f)
				return false;
			intersection = rayOrigin + rayDirection * distance;
			return true;
		}

		static DragHandle GetAxisHandle(int axisIndex, GizmoMode mode)
		{
			if (mode == GizmoMode::Translate)
				return axisIndex == 0 ? DragHandle::TranslateX :
					axisIndex == 1 ? DragHandle::TranslateY : DragHandle::TranslateZ;
			if (mode == GizmoMode::Scale)
				return axisIndex == 0 ? DragHandle::ScaleX :
					axisIndex == 1 ? DragHandle::ScaleY : DragHandle::ScaleZ;
			return axisIndex == 0 ? DragHandle::RotateX :
				axisIndex == 1 ? DragHandle::RotateY : DragHandle::RotateZ;
		}

		static bool IsTranslateHandle(DragHandle handle)
		{
			return handle == DragHandle::TranslateX ||
				handle == DragHandle::TranslateY ||
				handle == DragHandle::TranslateZ;
		}

		static bool IsScaleHandle(DragHandle handle)
		{
			return handle == DragHandle::ScaleX ||
				handle == DragHandle::ScaleY ||
				handle == DragHandle::ScaleZ;
		}

		static bool IsRotateHandle(DragHandle handle)
		{
			return handle == DragHandle::RotateX ||
				handle == DragHandle::RotateY ||
				handle == DragHandle::RotateZ;
		}

		KE::ObjectId FindObjectAtMouse(const KE::Scene& scene, const ImVec2& mouse,
			const ImVec2& viewportPos, const ImVec2& viewportSize,
			float centerX, float centerY, float currentZoom) const
		{
			const float viewHeight = BaseViewHeight / currentZoom;
			const float aspect = viewportSize.x / viewportSize.y;
			const float halfHeight = viewHeight * 0.5f;
			const float halfWidth = halfHeight * aspect;
			const float worldX = centerX - halfWidth +
				(mouse.x - viewportPos.x) / viewportSize.x * 2.0f * halfWidth;
			const float worldY = centerY + halfHeight -
				(mouse.y - viewportPos.y) / viewportSize.y * 2.0f * halfHeight;
			KE::ObjectId hitObjectId = 0;
			FindObjectAtPoint(scene.GetRootObjects(), glm::vec2(worldX, worldY), mouse,
				viewportPos, viewportSize, centerX, centerY, currentZoom, hitObjectId);
			return hitObjectId;
		}

		void FindObjectAtPoint(
			const std::vector<std::unique_ptr<KE::GameObject>>& objects,
			const glm::vec2& worldPoint, const ImVec2& mouse,
			const ImVec2& viewportPos, const ImVec2& viewportSize,
			float centerX, float centerY, float currentZoom,
			KE::ObjectId& hitObjectId) const
		{
			for (const auto& object : objects)
			{
				if (!object->IsActive())
					continue;

				const glm::mat4 worldTransform = GetWorldTransform(*object);
				const KE::SpriteComponent* sprite = object->GetComponent<KE::SpriteComponent>();
				bool hit = false;
				if (sprite && sprite->IsEnabled() && !sprite->GetTexturePath().empty())
				{
					const glm::mat4 spriteTransform = GetSpriteWorldTransform(*object, *sprite);
					const float determinant = glm::determinant(spriteTransform);
					if (std::isfinite(determinant) && std::abs(determinant) > 0.000001f)
					{
						const glm::vec4 origin = worldTransform * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
						const glm::vec4 localPoint = glm::inverse(spriteTransform) *
							glm::vec4(worldPoint.x, worldPoint.y, origin.z, 1.0f);
						if (std::abs(localPoint.w) > 0.000001f)
						{
							const float localX = localPoint.x / localPoint.w;
							const float localY = localPoint.y / localPoint.w;
							hit = std::abs(localX) <= 0.5f && std::abs(localY) <= 0.5f;
						}
					}
				}
				else
				{
					const ImVec2 objectCenter = WorldToScreen(
						worldTransform * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f),
						viewportPos, viewportSize, centerX, centerY, currentZoom);
					hit = Distance(mouse, objectCenter) <= 9.0f;
				}

				if (hit)
					hitObjectId = object->GetId();
				FindObjectAtPoint(object->GetChildren(), worldPoint, mouse,
					viewportPos, viewportSize, centerX, centerY, currentZoom, hitObjectId);
			}
		}

		static bool IntersectUnitCube(const glm::vec3& origin,
			const glm::vec3& direction, float& hitDistance)
		{
			float nearDistance = -FLT_MAX;
			float farDistance = FLT_MAX;
			for (int axis = 0; axis < 3; ++axis)
			{
				if (std::abs(direction[axis]) < 0.000001f)
				{
					if (origin[axis] < -0.5f || origin[axis] > 0.5f)
						return false;
					continue;
				}

				float first = (-0.5f - origin[axis]) / direction[axis];
				float second = (0.5f - origin[axis]) / direction[axis];
				if (first > second)
					std::swap(first, second);
				nearDistance = std::max(nearDistance, first);
				farDistance = std::min(farDistance, second);
				if (nearDistance > farDistance)
					return false;
			}
			hitDistance = nearDistance >= 0.0f ? nearDistance : farDistance;
			return hitDistance >= 0.0f && std::isfinite(hitDistance);
		}

		static bool IntersectUnitQuad(const glm::vec3& origin,
			const glm::vec3& direction, float& hitDistance)
		{
			if (std::abs(direction.z) < 0.000001f)
				return false;
			hitDistance = -origin.z / direction.z;
			if (!std::isfinite(hitDistance) || hitDistance < 0.0f)
				return false;
			const glm::vec3 hit = origin + direction * hitDistance;
			return std::abs(hit.x) <= 0.5f && std::abs(hit.y) <= 0.5f;
		}

		static bool TryRaycastLocalBounds(const glm::mat4& worldTransform,
			const glm::vec3& rayOrigin, const glm::vec3& rayDirection,
			bool isCube, float& hitDistance)
		{
			const float determinant = glm::determinant(worldTransform);
			if (!std::isfinite(determinant) || std::abs(determinant) < 0.000001f)
				return false;
			const glm::mat4 inverseTransform = glm::inverse(worldTransform);
			const glm::vec4 localOrigin =
				inverseTransform * glm::vec4(rayOrigin, 1.0f);
			const glm::vec4 localDirection =
				inverseTransform * glm::vec4(rayDirection, 0.0f);
			if (std::abs(localOrigin.w) < 0.000001f)
				return false;
			const glm::vec3 origin = glm::vec3(localOrigin) / localOrigin.w;
			const glm::vec3 direction(localDirection);
			return isCube
				? IntersectUnitCube(origin, direction, hitDistance)
				: IntersectUnitQuad(origin, direction, hitDistance);
		}

		KE::ObjectId FindObjectAtMouse3D(const KE::Scene& scene,
			const ImVec2& mouse, const ImVec2& viewportPos,
			const ImVec2& viewportSize) const
		{
			glm::vec3 rayOrigin;
			glm::vec3 rayDirection;
			if (!TryGetWorldRay3D(mouse, viewportPos, viewportSize,
				rayOrigin, rayDirection))
				return 0;
			KE::ObjectId hitObjectId = 0;
			float closestDistance = FLT_MAX;
			FindObjectAtRay3D(scene.GetRootObjects(), rayOrigin, rayDirection,
				mouse, viewportPos, viewportSize, closestDistance, hitObjectId);
			return hitObjectId;
		}

		void FindObjectAtRay3D(
			const std::vector<std::unique_ptr<KE::GameObject>>& objects,
			const glm::vec3& rayOrigin, const glm::vec3& rayDirection,
			const ImVec2& mouse, const ImVec2& viewportPos,
			const ImVec2& viewportSize, float& closestDistance,
			KE::ObjectId& hitObjectId) const
		{
			const glm::mat4 viewProjection = GetEditorViewProjection(viewportSize);
			const glm::vec3 cameraPosition = GetEditorCameraPosition();
			for (const auto& object : objects)
			{
				if (!object->IsActive())
					continue;

				const glm::mat4 objectTransform = GetWorldTransform(*object);
				bool hasPickableGeometry = false;
				float hitDistance = 0.0f;
				const KE::MeshComponent* mesh =
					object->GetComponent<KE::MeshComponent>();
				if (mesh && mesh->IsEnabled())
				{
					hasPickableGeometry = true;
					if (TryRaycastLocalBounds(objectTransform, rayOrigin,
						rayDirection, true, hitDistance) &&
						hitDistance < closestDistance)
					{
						closestDistance = hitDistance;
						hitObjectId = object->GetId();
					}
				}

				const KE::SpriteComponent* sprite =
					object->GetComponent<KE::SpriteComponent>();
				if (sprite && sprite->IsEnabled() && !sprite->GetTexturePath().empty())
				{
					hasPickableGeometry = true;
					if (TryRaycastLocalBounds(
						GetSpriteWorldTransform(*object, *sprite), rayOrigin,
						rayDirection, false, hitDistance) &&
						hitDistance < closestDistance)
					{
						closestDistance = hitDistance;
						hitObjectId = object->GetId();
					}
				}

				if (!hasPickableGeometry)
				{
					const glm::vec3 objectPosition(objectTransform *
						glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
					const float distanceAlongRay =
						glm::dot(objectPosition - rayOrigin, rayDirection);
					ImVec2 screenPosition;
					if (distanceAlongRay > 0.0f &&
						distanceAlongRay < closestDistance &&
						ProjectWorldPosition3D(objectPosition, viewProjection,
							viewportPos, viewportSize, screenPosition) &&
						Distance(mouse, screenPosition) <= 9.0f)
					{
						closestDistance = distanceAlongRay;
						hitObjectId = object->GetId();
					}
				}

				FindObjectAtRay3D(object->GetChildren(), rayOrigin,
					rayDirection, mouse, viewportPos, viewportSize,
					closestDistance, hitObjectId);
			}
		}

		void CancelDrag()
		{
			activeDrag = DragHandle::None;
			dragIs3D = false;
			dragObjectId = 0;
			dragScene = nullptr;
		}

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

		glm::vec3 GetEditorCameraPosition() const
		{
			const float yaw = glm::radians(editorCameraYaw);
			const float pitch = glm::radians(editorCameraPitch);
			const float horizontalDistance = editorCameraDistance * std::cos(pitch);
			return editorCameraTarget + glm::vec3(
				horizontalDistance * std::cos(yaw),
				editorCameraDistance * std::sin(pitch),
				-horizontalDistance * std::sin(yaw));
		}

		void UpdateCamera3D(const ImVec2& viewportPos, const ImVec2& viewportSize)
		{
			ImGuiIO& io = ImGui::GetIO();
			const ImVec2 viewportMax(
				viewportPos.x + viewportSize.x,
				viewportPos.y + viewportSize.y);
			const bool hovered = ImGui::IsWindowHovered() &&
				ImGui::IsMouseHoveringRect(viewportPos, viewportMax);

			if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
			{
				if (io.KeyCtrl)
					isCtrlPanning3D = true;
				else
					isOrbiting3D = true;
			}
			if (isOrbiting3D && ImGui::IsMouseDown(ImGuiMouseButton_Right))
			{
				editorCameraYaw += io.MouseDelta.x * 0.25f;
				editorCameraPitch = std::clamp(
					editorCameraPitch - io.MouseDelta.y * 0.25f, 5.0f, 85.0f);
			}
			else
				isOrbiting3D = false;

			if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Middle))
				isPanning3D = true;
			const bool isPanningWithMouse =
				(isPanning3D && ImGui::IsMouseDown(ImGuiMouseButton_Middle)) ||
				(isCtrlPanning3D && ImGui::IsMouseDown(ImGuiMouseButton_Right));
			if (isPanningWithMouse)
			{
				const glm::vec3 position = GetEditorCameraPosition();
				const glm::vec3 forward = glm::normalize(editorCameraTarget - position);
				const glm::vec3 right = glm::normalize(
					glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
				const glm::vec3 cameraUp = glm::normalize(glm::cross(right, forward));
				const float worldPerPixel = 2.0f * editorCameraDistance *
					std::tan(glm::radians(30.0f)) / viewportSize.y;
				editorCameraTarget += (-right * io.MouseDelta.x +
					cameraUp * io.MouseDelta.y) * worldPerPixel;
			}
			else
			{
				isPanning3D = false;
				isCtrlPanning3D = false;
			}

			if (hovered && io.MouseWheel != 0.0f)
			{
				editorCameraDistance = std::clamp(
					editorCameraDistance * std::pow(0.85f, io.MouseWheel),
					0.1f, 10000.0f);
			}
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

		void RenderGrid3D(ImDrawList* drawList, const ImVec2& viewportPos,
			const ImVec2& viewportSize) const
		{
			const float aspect = viewportSize.x / viewportSize.y;
			const glm::mat4 projection = glm::perspective(
				glm::radians(60.0f), aspect, 0.01f, 10000.0f);
			const glm::mat4 view = glm::lookAt(
				GetEditorCameraPosition(), editorCameraTarget,
				glm::vec3(0.0f, 1.0f, 0.0f));
			const glm::mat4 viewProjection = projection * view;
			const float spacing = GetGridSpacing(editorCameraDistance * 1.2f);
			const float radius = editorCameraDistance * 3.0f;
			const int lineCount = std::clamp(
				static_cast<int>(std::ceil(radius / spacing)), 1, 80);
			const float centerX = std::floor(editorCameraTarget.x / spacing);
			const float centerZ = std::floor(editorCameraTarget.z / spacing);
			const float minX = editorCameraTarget.x - radius;
			const float maxX = editorCameraTarget.x + radius;
			const float minZ = editorCameraTarget.z - radius;
			const float maxZ = editorCameraTarget.z + radius;
			const ImVec2 viewportMax(
				viewportPos.x + viewportSize.x,
				viewportPos.y + viewportSize.y);
			const auto projectLineToScreen = [&](const glm::vec3& startPoint,
				const glm::vec3& endPoint, ImVec2& screenStart, ImVec2& screenEnd)
			{
				const glm::vec4 startClip =
					viewProjection * glm::vec4(startPoint, 1.0f);
				const glm::vec4 endClip =
					viewProjection * glm::vec4(endPoint, 1.0f);
				float minT = 0.0f;
				float maxT = 1.0f;
				const auto clipAgainstPlane = [&](float startDistance, float endDistance)
				{
					if (!std::isfinite(startDistance) || !std::isfinite(endDistance) ||
						(startDistance < 0.0f && endDistance < 0.0f))
						return false;
					if (startDistance >= 0.0f && endDistance >= 0.0f)
						return true;

					const float t = startDistance / (startDistance - endDistance);
					if (startDistance < 0.0f)
						minT = std::max(minT, t);
					else
						maxT = std::min(maxT, t);
					return minT <= maxT;
				};
				const auto planeDistance = [](const glm::vec4& clip, int plane)
				{
					switch (plane)
					{
					case 0: return clip.w + clip.x;
					case 1: return clip.w - clip.x;
					case 2: return clip.w + clip.y;
					case 3: return clip.w - clip.y;
					case 4: return clip.w + clip.z;
					case 5: return clip.w - clip.z;
					default: return clip.w - 0.01f;
					}
				};
				for (int plane = 0; plane < 7; ++plane)
				{
					if (!clipAgainstPlane(
						planeDistance(startClip, plane), planeDistance(endClip, plane)))
						return false;
				}

				const glm::vec4 delta = endClip - startClip;
				const glm::vec4 clippedStart = startClip + delta * minT;
				const glm::vec4 clippedEnd = startClip + delta * maxT;
				const float startNdcX = clippedStart.x / clippedStart.w;
				const float startNdcY = clippedStart.y / clippedStart.w;
				const float endNdcX = clippedEnd.x / clippedEnd.w;
				const float endNdcY = clippedEnd.y / clippedEnd.w;
				if (!std::isfinite(startNdcX) || !std::isfinite(startNdcY) ||
					!std::isfinite(endNdcX) || !std::isfinite(endNdcY))
					return false;

				screenStart = ImVec2(
					viewportPos.x + (startNdcX * 0.5f + 0.5f) * viewportSize.x,
					viewportPos.y + (0.5f - startNdcY * 0.5f) * viewportSize.y);
				screenEnd = ImVec2(
					viewportPos.x + (endNdcX * 0.5f + 0.5f) * viewportSize.x,
					viewportPos.y + (0.5f - endNdcY * 0.5f) * viewportSize.y);
				return true;
			};

			drawList->PushClipRect(viewportPos, viewportMax, true);
			for (int offset = -lineCount; offset <= lineCount; ++offset)
			{
				const float x = (centerX + offset) * spacing;
				ImVec2 start;
				ImVec2 end;
				if (projectLineToScreen(
					glm::vec3(x, 0.0f, minZ), glm::vec3(x, 0.0f, maxZ), start, end))
				{
					const bool isZAxis = std::abs(x) < spacing * 0.001f;
					drawList->AddLine(start, end,
						isZAxis ? IM_COL32(100, 150, 220, 190) :
							IM_COL32(145, 160, 180, 85),
						isZAxis ? 1.5f : 1.0f);
				}

				const float z = (centerZ + offset) * spacing;
				if (projectLineToScreen(
					glm::vec3(minX, 0.0f, z), glm::vec3(maxX, 0.0f, z), start, end))
				{
					const bool isXAxis = std::abs(z) < spacing * 0.001f;
					drawList->AddLine(start, end,
						isXAxis ? IM_COL32(215, 100, 100, 190) :
							IM_COL32(145, 160, 180, 85),
						isXAxis ? 1.5f : 1.0f);
				}
			}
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
		static constexpr float Pi = 3.14159265358979323846f;
		float viewCenterX;
		float viewCenterY;
		float zoom;
		glm::vec3 editorCameraTarget;
		float editorCameraYaw;
		float editorCameraPitch;
		float editorCameraDistance;
		bool isOrbiting3D;
		bool isPanning3D;
		bool isCtrlPanning3D;
		bool isPanning;
		bool cameraManuallyAdjusted;
		GizmoMode activeTool;
		DragHandle activeDrag;
		KE::ObjectId dragObjectId;
		const KE::Scene* dragScene;
		glm::vec3 dragStartPosition;
		glm::vec3 dragStartRotation;
		glm::vec3 dragStartScale;
		glm::vec3 dragStartWorldPosition;
		glm::mat4 dragStartParentInverse;
		ImVec2 dragStartMouse;
		ImVec2 dragCenter;
		ImVec2 dragScaleAxis;
		float dragLastAngle;
		float dragAccumulatedAngle;
		float dragPixelsPerWorldUnit;
		bool dragIs3D;
		glm::vec3 dragAxisWorld;
		int dragAxisIndex;
		float dragStartAxisParameter;
		float dragWorldLength;
		glm::vec3 dragRotationStartVector;
		bool dragRotationUsesScreen;
		float dragRotationScreenSign;
		std::shared_ptr<KE::Texture> cameraIconTexture;
		std::string cameraProjectPath;
		int lastSceneWidth = 0;
		int lastSceneHeight = 0;
	};
}

#endif
