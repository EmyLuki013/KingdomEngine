#ifndef GAME_OBJECTS_WINDOW_H
#define GAME_OBJECTS_WINDOW_H

#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/ImGui/ImWindow.h>
#include <KingdomEngine/Scene/Scene.h>

#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/Utils/SceneEditorContext.h"
#include "KingdomEditor/Utils/SceneFileUtils.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace Editor
{
	class GameObjectsWindow : public KE::ImWindow
	{
	private:
		enum class ObjectAction
		{
			None,
			Copy,
			Paste,
			Duplicate,
			Delete
		};

		struct PendingObjectAction
		{
			ObjectAction action = ObjectAction::None;
			KE::ObjectId objectId = 0;
			KE::ObjectId parentId = 0;
			KE::ObjectId anchorId = 0;
		};

		inline static std::unique_ptr<KE::Scene> clipboardScene;
		inline static KE::ObjectId clipboardObjectId = 0;

	public:
		GameObjectsWindow() : KE::ImWindow("Objects", 0, 19, 172, 334, true, false, KE::DockSide::LEFT_TOP)
		{

		}

		void OnReady() override
		{

		}

		void OnRender() override
		{
			KE::Application* application = KE::Application::GetInstance();
			if (!application)
			{
				ImGui::TextDisabled("Engine application is not available");
				return;
			}

			KE::SceneManager& sceneManager = application->GetSceneManager();
			KE::Scene* scene = sceneManager.GetActiveScene();
			if (!scene)
			{
				ImGui::TextDisabled("No active scene");
				DeselectOnBackgroundClick();
				return;
			}

			RenderSceneSelector(sceneManager, *scene);
			scene = sceneManager.GetActiveScene();
			if (!scene)
				return;
			ImGui::Text("%s%s", scene->GetName().c_str(), scene->IsDirty() ? " *" : "");
			if (ImGui::Button("New Scene"))
			{
				CreateNewScene(sceneManager);
				scene = sceneManager.GetActiveScene();
				if (!scene)
					return;
			}
			ImGui::SameLine();
			if (ImGui::Button("Save Scene"))
				SaveScene(sceneManager);

			ImGui::Separator();
			if (ImGui::Button("Add Object"))
			{
				if (KE::GameObject* object = scene->CreateObject("GameObject"))
					selectedSceneObjectId = object->GetId();
			}
			ImGui::SameLine();
			KE::GameObject* selectedObject = scene->FindObject(selectedSceneObjectId);
			ImGui::BeginDisabled(selectedObject == nullptr);
			if (ImGui::Button("Add Child"))
			{
				if (KE::GameObject* object = scene->CreateObject("GameObject", selectedSceneObjectId))
					selectedSceneObjectId = object->GetId();
			}
			ImGui::EndDisabled();
			ImGui::SameLine();
			ImGui::BeginDisabled(selectedObject == nullptr);
			if (ImGui::Button("Delete"))
			{
				scene->DestroyObject(selectedSceneObjectId);
				selectedSceneObjectId = 0;
			}
			ImGui::EndDisabled();
			ImGui::TextDisabled("Right-click an object for Copy, Paste, and Duplicate");

			ImGui::Separator();
			PendingObjectAction pendingObjectAction;
			RenderKeyboardShortcuts(*scene, pendingObjectAction);
			if (scene->GetRootObjects().empty())
				ImGui::TextDisabled("Scene is empty");
			else
			{
				PendingReorder pendingReorder;
				for (const auto& object : scene->GetRootObjects())
					RenderObject(*object, pendingReorder, pendingObjectAction);
				if (pendingReorder.sourceId != 0)
					ApplyPendingReorder(*scene, pendingReorder);
			}
			if (pendingObjectAction.action != ObjectAction::None)
				ApplyPendingObjectAction(*scene, pendingObjectAction);
			DeselectOnBackgroundClick();
		}

	private:
		struct PendingReorder
		{
			KE::ObjectId sourceId = 0;
			KE::ObjectId targetId = 0;
			bool placeAfter = false;
		};

		static void DeselectOnBackgroundClick()
		{
			if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
				!ImGui::IsAnyItemHovered())
				selectedSceneObjectId = 0;
		}

		static void ApplyPendingReorder(KE::Scene& scene, const PendingReorder& pending)
		{
			KE::GameObject* source = scene.FindObject(pending.sourceId);
			KE::GameObject* target = scene.FindObject(pending.targetId);
			if (!source || !target)
			{
				LOG_WARN("Could not reorder objects: source or target no longer exists");
				return;
			}
			if (source->GetParent() != target->GetParent())
			{
				LOG_WARN("Objects can only be reordered among siblings");
				return;
			}

			std::size_t sourceIndex = 0;
			std::size_t targetIndex = 0;
			if (!scene.GetSiblingIndex(source->GetId(), sourceIndex) ||
				!scene.GetSiblingIndex(target->GetId(), targetIndex))
			{
				LOG_ERROR("Could not determine object sibling order");
				return;
			}

			if (sourceIndex < targetIndex)
				--targetIndex;
			scene.SetSiblingIndex(source->GetId(),
				targetIndex + (pending.placeAfter ? 1 : 0));
		}

		static bool CanPaste()
		{
			return clipboardScene && clipboardObjectId != 0 &&
				clipboardScene->FindObject(clipboardObjectId) != nullptr;
		}

		static bool CanPasteAsSibling(const KE::Scene& scene,
			KE::ObjectId targetObjectId)
		{
			return CanPaste() &&
				(targetObjectId == 0 || scene.FindObject(targetObjectId) != nullptr);
		}

		static void QueuePaste(const KE::Scene& scene, KE::ObjectId targetObjectId,
			PendingObjectAction& pending)
		{
			if (!CanPasteAsSibling(scene, targetObjectId))
				return;

			const KE::GameObject* target = scene.FindObject(targetObjectId);
			pending.action = ObjectAction::Paste;
			pending.objectId = clipboardObjectId;
			if (target)
			{
				const KE::GameObject* destinationParent = target->GetParent();
				pending.parentId = destinationParent ? destinationParent->GetId() : 0;
				pending.anchorId = target->GetId();
			}
		}

		static void RenderKeyboardShortcuts(KE::Scene& scene,
			PendingObjectAction& pending)
		{
			const ImGuiIO& io = ImGui::GetIO();
			if (!ImGui::IsWindowFocused() || io.WantTextInput || !io.KeyCtrl)
				return;

			if (ImGui::IsKeyPressed(ImGuiKey_C, false) &&
				scene.FindObject(selectedSceneObjectId))
			{
				pending.action = ObjectAction::Copy;
				pending.objectId = selectedSceneObjectId;
			}
			else if (ImGui::IsKeyPressed(ImGuiKey_V, false) &&
				CanPasteAsSibling(scene, selectedSceneObjectId))
				QueuePaste(scene, selectedSceneObjectId, pending);
			else if (ImGui::IsKeyPressed(ImGuiKey_D, false) &&
				scene.FindObject(selectedSceneObjectId))
			{
				pending.action = ObjectAction::Duplicate;
				pending.objectId = selectedSceneObjectId;
			}
		}

		static void ApplyPendingObjectAction(KE::Scene& scene,
			const PendingObjectAction& pending)
		{
			switch (pending.action)
			{
			case ObjectAction::Copy:
				if (scene.FindObject(pending.objectId))
				{
					std::unique_ptr<KE::Scene> copiedScene(new KE::Scene("Clipboard"));
					KE::GameObject* copiedObject = copiedScene->CloneObjectFrom(
						scene, pending.objectId);
					if (!copiedObject)
					{
						LOG_ERROR("Could not copy GameObject and its children");
						break;
					}
					clipboardObjectId = copiedObject->GetId();
					clipboardScene = std::move(copiedScene);
				}
				break;
			case ObjectAction::Paste:
			{
				const KE::GameObject* copiedObject = clipboardScene
					? clipboardScene->FindObject(pending.objectId) : nullptr;
				if (!copiedObject)
				{
					LOG_ERROR("Could not paste GameObject: clipboard is unavailable");
					break;
				}
				const std::string pastedName = copiedObject->GetName() + " Copy";
				KE::GameObject* pasted = scene.CloneObjectFrom(*clipboardScene,
					pending.objectId, pending.parentId);
				if (!pasted)
				{
					LOG_ERROR("Could not paste GameObject and its children");
					break;
				}
				pasted->SetName(pastedName);
				std::size_t anchorIndex = 0;
				if (scene.GetSiblingIndex(pending.anchorId, anchorIndex))
					scene.SetSiblingIndex(pasted->GetId(), anchorIndex + 1);
				selectedSceneObjectId = pasted->GetId();
				break;
			}
			case ObjectAction::Duplicate:
			{
				KE::GameObject* duplicate = scene.DuplicateObject(pending.objectId);
				if (!duplicate)
				{
					LOG_ERROR("Could not duplicate GameObject and its children");
					break;
				}
				selectedSceneObjectId = duplicate->GetId();
				break;
			}
			case ObjectAction::Delete:
				if (scene.DestroyObject(pending.objectId))
					selectedSceneObjectId = 0;
				break;
			case ObjectAction::None:
				break;
			}
		}

		static void RenderSceneSelector(KE::SceneManager& sceneManager, KE::Scene& scene)
		{
			const std::filesystem::path activePath = sceneManager.GetActiveScenePath();
			const std::string preview = activePath.empty() ? scene.GetName() : activePath.filename().string();
			if (!ImGui::BeginCombo("Scene", preview.c_str()))
				return;

			Project* project = ProjectManager::Get().GetLoadedProject();
			if (project)
			{
				const std::filesystem::path directory = std::filesystem::path(project->properties.path) / "scenes";
				std::error_code error;
				if (std::filesystem::exists(directory, error) && !error)
				{
					std::vector<std::filesystem::path> paths;
					std::filesystem::directory_iterator iterator(directory, error);
					const std::filesystem::directory_iterator end;
					while (!error && iterator != end)
					{
						std::error_code entryError;
						if (iterator->is_regular_file(entryError) && !entryError)
						{
							if (SceneFileUtils::IsSceneFile(iterator->path()) ||
								SceneFileUtils::IsLegacySceneFile(iterator->path()))
								paths.push_back(iterator->path());
						}
						else if (entryError)
						{
							LOG_ERROR("Could not inspect scene file: " + entryError.message());
						}

						iterator.increment(error);
					}
					if (error)
						LOG_ERROR("Could not enumerate scene files: " + error.message());

					std::sort(paths.begin(), paths.end());
					for (const auto& path : paths)
					{
						const bool selected = path.lexically_normal() == activePath.lexically_normal();
						if (ImGui::Selectable(path.filename().string().c_str(), selected))
						{
							if (scene.IsDirty() && !SaveScene(sceneManager))
							{
								ImGui::EndCombo();
								return;
							}

							std::filesystem::path loadPath = path;
							std::string migrationError;
							if (SceneFileUtils::IsLegacySceneFile(path))
							{
								if (!SceneFileUtils::MigrateLegacySceneFile(path, loadPath, migrationError))
									LOG_WARN("Could not migrate scene file: " + migrationError);
							}

							std::string loadError;
							if (sceneManager.LoadScene(loadPath, loadError))
							{
								selectedSceneObjectId = 0;
								ImGui::EndCombo();
								return;
							}
							else
								LOG_ERROR("Could not load scene: " + loadError);
						}
						if (selected)
							ImGui::SetItemDefaultFocus();
					}
				}
				else if (error)
					LOG_ERROR("Could not access scene directory: " + error.message());
			}
			ImGui::EndCombo();
		}

		static bool SaveScene(KE::SceneManager& sceneManager)
		{
			Project* project = ProjectManager::Get().GetLoadedProject();
			if (!project)
			{
				LOG_ERROR("Could not save scene: no project is open");
				return false;
			}

			std::string error;
			if (!SceneFileUtils::SaveActiveScene(sceneManager, project->properties.path,
				error))
			{
				LOG_ERROR("Could not save scene: " + error);
				return false;
			}
			project->SaveKepFile();
			LOG_INFO("Saved scene: " + sceneManager.GetActiveScenePath().string());
			return true;
		}

		static void CreateNewScene(KE::SceneManager& sceneManager)
		{
			const KE::Scene* currentScene = sceneManager.GetActiveScene();
			if (currentScene && currentScene->IsDirty())
			{
				std::string saveError;
				if (!sceneManager.SaveActiveScene(saveError))
				{
					LOG_ERROR("Save the current scene before creating another one: " + saveError);
					return;
				}
			}

			sceneManager.CreateScene("New Scene");
			selectedSceneObjectId = 0;
			Project* project = ProjectManager::Get().GetLoadedProject();
			if (!project)
			{
				LOG_ERROR("Could not create scene: no project is open");
				return;
			}

			std::string error;
			if (!SceneFileUtils::SaveActiveScene(sceneManager, project->properties.path,
				error))
				LOG_ERROR("Could not create scene: " + error);
			else
			{
				project->SaveKepFile();
			}
		}

		static void RenderObject(KE::GameObject& object, PendingReorder& pendingReorder,
			PendingObjectAction& pendingObjectAction)
		{
			ImGui::PushID(std::to_string(object.GetId()).c_str());
			ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow |
				ImGuiTreeNodeFlags_OpenOnDoubleClick |
				ImGuiTreeNodeFlags_SpanAvailWidth;
			if (object.GetId() == selectedSceneObjectId)
				flags |= ImGuiTreeNodeFlags_Selected;
			const bool hasChildren = !object.GetChildren().empty();
			if (!hasChildren)
				flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

			const bool open = ImGui::TreeNodeEx(object.GetName().c_str(), flags);
			const ImVec2 rowMin = ImGui::GetItemRectMin();
			const ImVec2 rowMax = ImGui::GetItemRectMax();
			if (ImGui::IsItemClicked())
				selectedSceneObjectId = object.GetId();
			if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
				selectedSceneObjectId = object.GetId();
			if (ImGui::BeginPopupContextItem("GameObjectContextMenu",
				ImGuiPopupFlags_MouseButtonRight))
			{
				if (ImGui::MenuItem("Copy", "Ctrl+C"))
				{
					pendingObjectAction.action = ObjectAction::Copy;
					pendingObjectAction.objectId = object.GetId();
				}
				if (ImGui::MenuItem("Paste as Sibling", "Ctrl+V", false,
					CanPasteAsSibling(*object.GetScene(), object.GetId())))
					QueuePaste(*object.GetScene(), object.GetId(), pendingObjectAction);
				if (ImGui::MenuItem("Duplicate", "Ctrl+D"))
				{
					pendingObjectAction.action = ObjectAction::Duplicate;
					pendingObjectAction.objectId = object.GetId();
				}
				ImGui::Separator();
				if (ImGui::MenuItem("Delete"))
				{
					pendingObjectAction.action = ObjectAction::Delete;
					pendingObjectAction.objectId = object.GetId();
				}
				ImGui::EndPopup();
			}
			if (ImGui::BeginDragDropSource())
			{
				const KE::ObjectId draggedId = object.GetId();
				ImGui::SetDragDropPayload("KINGDOM_ENGINE_OBJECT", &draggedId,
					sizeof(draggedId));
				ImGui::TextUnformatted(object.GetName().c_str());
				ImGui::EndDragDropSource();
			}
			if (ImGui::BeginDragDropTarget())
			{
				if (const ImGuiPayload* payload =
					ImGui::AcceptDragDropPayload("KINGDOM_ENGINE_OBJECT"))
				{
					if (payload->IsDelivery() && payload->DataSize == sizeof(KE::ObjectId))
					{
						std::memcpy(&pendingReorder.sourceId, payload->Data,
							sizeof(pendingReorder.sourceId));
						pendingReorder.targetId = object.GetId();
						pendingReorder.placeAfter = ImGui::GetMousePos().y >
							(rowMin.y + rowMax.y) * 0.5f;
					}
					else if (payload->IsDelivery())
						LOG_WARN("Ignoring invalid object drag-and-drop payload");
				}
				ImGui::EndDragDropTarget();
			}
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("Drag among siblings to change render order");
			if (hasChildren && open)
			{
				for (const auto& child : object.GetChildren())
					RenderObject(*child, pendingReorder, pendingObjectAction);
				ImGui::TreePop();
			}
			ImGui::PopID();
		}
	};
}

#endif
