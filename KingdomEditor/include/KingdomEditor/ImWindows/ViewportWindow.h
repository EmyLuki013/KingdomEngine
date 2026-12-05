#ifndef VIEWPORT_WINDOW_H
#define VIEWPORT_WINDOW_H

#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/ImGui/ImWindow.h>
#include <KingdomEngine/Scene/GameObject.h>
#include <KingdomEngine/Scene/Scene.h>
#include <KingdomEngine/Scene/SpriteComponent.h>
#include <KingdomEngine/Scene/Transform.h>

#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/Utils/SceneEditorContext.h"

#include <algorithm>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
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
			ScaleXY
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
				drawList->AddText(
					ImVec2(pos.x + 12.0f, pos.y + 10.0f),
					IM_COL32(225, 230, 238, 230),
					"Right-drag: orbit   Ctrl+right/middle-drag: pan   Wheel: zoom");
				drawList->AddText(
					ImVec2(pos.x + 12.0f, pos.y + 28.0f),
					IM_COL32(170, 180, 195, 220),
					"Mesh Cube is supported; other models and 3D gizmos are not available yet");
			}
			ImGui::Dummy(available);
		}

	private:
		void RenderToolbar(bool isEditingScene, KE::Scene* scene)
		{
			const bool is2DScene = scene && scene->GetMode() == KE::SceneMode::TwoD;
			ImGui::BeginDisabled(!isEditingScene || !is2DScene);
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

		void CancelDrag()
		{
			activeDrag = DragHandle::None;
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
		std::string cameraProjectPath;
		int lastSceneWidth = 0;
		int lastSceneHeight = 0;
	};
}

#endif
