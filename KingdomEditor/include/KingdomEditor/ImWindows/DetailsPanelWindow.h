#ifndef DETAILS_PANEL_WINDOW_H
#define DETAILS_PANEL_WINDOW_H

#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/ImGui/ImWindow.h>
#include <KingdomEngine/Scene/AudioStreamComponent.h>
#include <KingdomEngine/Scene/Camera2DComponent.h>
#include <KingdomEngine/Scene/Camera3DComponent.h>
#include <KingdomEngine/Scene/Scene.h>
#include <KingdomEngine/Scene/LabelComponent.h>
#include <KingdomEngine/Scene/MeshComponent.h>
#include <KingdomEngine/Scene/ScriptComponent.h>
#include <KingdomEngine/Scene/SpriteComponent.h>

#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/Utils/SceneEditorContext.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <vector>

namespace Editor
{
	class DetailsPanelWindow : public KE::ImWindow
	{
	public:
		DetailsPanelWindow() : KE::ImWindow("Properties", 1184, 19, 182, 578, true, false, KE::DockSide::RIGHT)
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

			KE::Scene* scene = application->GetSceneManager().GetActiveScene();
			KE::GameObject* object = scene ? scene->FindObject(selectedSceneObjectId) : nullptr;
			static KE::ObjectId editingObjectId = 0;
			static const KE::Scene* editingScene = nullptr;
			static char nameBuffer[256] = "";
			static KE::ObjectId labelEditingObjectId = 0;
			static const KE::Scene* labelEditingScene = nullptr;
			static char labelTextBuffer[1024] = "";
			static std::filesystem::path texturePickerRoot;
			static std::filesystem::path texturePickerDirectory;
			static bool refreshTexturePicker = false;
			static std::filesystem::path fontPickerRoot;
			static std::filesystem::path fontPickerDirectory;
			static bool refreshFontPicker = false;
			static std::filesystem::path audioPickerRoot;
			static std::filesystem::path audioPickerDirectory;
			static bool refreshAudioPicker = false;
			static std::filesystem::path scriptPickerRoot;
			static std::vector<std::filesystem::path> scriptPickerScripts;
			static std::string scriptPickerError;
			static bool refreshScriptPicker = false;
			if (!object)
			{
				selectedSceneObjectId = 0;
				editingObjectId = 0;
				editingScene = nullptr;
				ImGui::TextDisabled("Select an object to inspect its properties");
				return;
			}

			if (editingScene != scene || editingObjectId != object->GetId())
			{
				editingScene = scene;
				editingObjectId = object->GetId();
				std::strncpy(nameBuffer, object->GetName().c_str(), sizeof(nameBuffer) - 1);
				nameBuffer[sizeof(nameBuffer) - 1] = '\0';
			}

			if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer)))
				object->SetName(nameBuffer);

			bool active = object->IsActive();
			if (ImGui::Checkbox("Active", &active))
				object->SetActive(active);

			std::size_t siblingIndex = 0;
			if (scene->GetSiblingIndex(object->GetId(), siblingIndex))
			{
				const std::size_t siblingCount = object->GetParent()
					? object->GetParent()->GetChildren().size()
					: scene->GetRootObjects().size();
				int renderOrder = static_cast<int>(siblingIndex + 1);
				ImGui::BeginDisabled(siblingCount <= 1);
				ImGui::SetNextItemWidth(-FLT_MIN);
				if (ImGui::InputInt("Render Order", &renderOrder))
				{
					renderOrder = std::clamp(renderOrder, 1,
						static_cast<int>(siblingCount));
					scene->SetSiblingIndex(object->GetId(),
						static_cast<std::size_t>(renderOrder - 1));
				}
				ImGui::EndDisabled();
				if (ImGui::IsItemHovered())
					ImGui::SetTooltip("Lower sibling order is rendered on top");
			}

			ImGui::Separator();
			ImGui::TextUnformatted("Transform Component");
			KE::Transform& transform = object->GetTransform();
			bool transformChanged = false;
			transformChanged |= RenderVector3Input("Position", transform.position);
			transformChanged |= RenderVector3Input("Rotation", transform.rotation);
			transformChanged |= RenderVector3Input("Scale", transform.scale);
			if (transformChanged)
				scene->MarkDirty();

			bool transformEnabled = transform.IsEnabled();
			if (ImGui::Checkbox("Enabled##Transform", &transformEnabled))
				transform.SetEnabled(transformEnabled);

			ImGui::Separator();
			KE::SpriteComponent* sprite = object->GetComponent<KE::SpriteComponent>();
			KE::ScriptComponent* script = object->GetComponent<KE::ScriptComponent>();
			KE::LabelComponent* label = object->GetComponent<KE::LabelComponent>();
			KE::AudioStreamComponent* audioStream = object->GetComponent<KE::AudioStreamComponent>();
			KE::Camera2DComponent* camera = object->GetComponent<KE::Camera2DComponent>();
			KE::Camera3DComponent* camera3D = object->GetComponent<KE::Camera3DComponent>();
			KE::MeshComponent* mesh = object->GetComponent<KE::MeshComponent>();
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.42f, 0.72f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.20f, 0.50f, 0.82f, 1.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.35f, 0.64f, 1.0f));
			if (ImGui::Button("Add Component"))
				ImGui::OpenPopup("AddComponentPopup");
			ImGui::PopStyleColor(3);
			ImGui::Separator();
			if (ImGui::BeginPopup("AddComponentPopup"))
			{
				ImGui::MenuItem("Transform (required)", nullptr, true, false);
				if (ImGui::MenuItem("Mesh", nullptr, false, mesh == nullptr))
					mesh = object->AddComponent<KE::MeshComponent>();
				if (ImGui::MenuItem("Sprite", nullptr, false, sprite == nullptr))
					sprite = object->AddComponent<KE::SpriteComponent>();
				if (ImGui::MenuItem("Lua Script", nullptr, false, script == nullptr))
					script = object->AddComponent<KE::ScriptComponent>();
				if (ImGui::MenuItem("Label", nullptr, false, label == nullptr))
					label = object->AddComponent<KE::LabelComponent>();
				if (ImGui::MenuItem("AudioStream", nullptr, false, audioStream == nullptr))
					audioStream = object->AddComponent<KE::AudioStreamComponent>();
				if (ImGui::MenuItem("Camera 2D", nullptr, false, camera == nullptr))
				{
					camera = object->AddComponent<KE::Camera2DComponent>();
					camera->SetCurrent(true);
				}
				if (ImGui::MenuItem("Camera 3D", nullptr, false, camera3D == nullptr))
				{
					camera3D = object->AddComponent<KE::Camera3DComponent>();
					camera3D->SetCurrent(true);
				}
				ImGui::EndPopup();
			}

			if (camera)
			{
				ImGui::TextUnformatted("Camera 2D Component");
				bool cameraEnabled = camera->IsEnabled();
				if (ImGui::Checkbox("Enabled##Camera2D", &cameraEnabled))
					camera->SetEnabled(cameraEnabled);
				bool isCurrentCamera = camera->IsCurrent();
				if (ImGui::Checkbox("Current##Camera2D", &isCurrentCamera))
					camera->SetCurrent(isCurrentCamera);
				float cameraZoom = camera->GetZoom();
				if (ImGui::DragFloat("Zoom##Camera2D", &cameraZoom, 0.01f,
					0.05f, 50.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp))
					camera->SetZoom(cameraZoom);
				if (ImGui::Button("Remove Camera 2D"))
				{
					object->RemoveComponent<KE::Camera2DComponent>();
					camera = nullptr;
				}
				if (camera3D || sprite || script || label || audioStream)
					ImGui::Separator();
			}

			if (camera3D)
			{
				ImGui::TextUnformatted("Camera 3D Component");
				bool camera3DEnabled = camera3D->IsEnabled();
				if (ImGui::Checkbox("Enabled##Camera3D", &camera3DEnabled))
					camera3D->SetEnabled(camera3DEnabled);
				bool isCurrentCamera3D = camera3D->IsCurrent();
				if (ImGui::Checkbox("Current##Camera3D", &isCurrentCamera3D))
					camera3D->SetCurrent(isCurrentCamera3D);
				float fieldOfView = camera3D->GetFieldOfView();
				if (ImGui::DragFloat("Field of View##Camera3D", &fieldOfView,
					0.1f, 1.0f, 179.0f, "%.1f deg",
					ImGuiSliderFlags_AlwaysClamp))
					camera3D->SetFieldOfView(fieldOfView);
				float nearClipPlane = camera3D->GetNearClipPlane();
				if (ImGui::DragFloat("Near Clip##Camera3D", &nearClipPlane,
					0.001f, 0.001f, camera3D->GetFarClipPlane() - 0.001f,
					"%.3f", ImGuiSliderFlags_AlwaysClamp))
					camera3D->SetNearClipPlane(nearClipPlane);
				float farClipPlane = camera3D->GetFarClipPlane();
				if (ImGui::DragFloat("Far Clip##Camera3D", &farClipPlane,
					1.0f, camera3D->GetNearClipPlane() + 0.001f,
					1000000.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp))
					camera3D->SetFarClipPlane(farClipPlane);
				if (scene && scene->GetMode() == KE::SceneMode::TwoD)
					ImGui::TextDisabled("Switch the scene to 3D or Hybrid to use this camera");
				if (ImGui::Button("Remove Camera 3D"))
				{
					object->RemoveComponent<KE::Camera3DComponent>();
					camera3D = nullptr;
				}
				if (sprite || script || label || audioStream || mesh)
					ImGui::Separator();
			}

			if (sprite)
			{
				ImGui::TextUnformatted("Sprite Component");
				bool spriteEnabled = sprite->IsEnabled();
				if (ImGui::Checkbox("Enabled##Sprite", &spriteEnabled))
					sprite->SetEnabled(spriteEnabled);
				float pixelsPerUnit = sprite->GetPixelsPerUnit();
				if (ImGui::DragFloat("Pixels Per Unit", &pixelsPerUnit, 1.0f,
					1.0f, 10000.0f, "%.0f", ImGuiSliderFlags_AlwaysClamp))
					sprite->SetPixelsPerUnit(pixelsPerUnit);
				if (ImGui::IsItemHovered())
					ImGui::SetTooltip("Sprite size uses the texture resolution, or frame dimensions when Sprite Sheet is enabled");
				bool flipX = sprite->IsFlippedHorizontally();
				if (ImGui::Checkbox("Flip X##Sprite", &flipX))
					sprite->SetFlippedHorizontally(flipX);
				ImGui::SameLine();
				bool flipY = sprite->IsFlippedVertically();
				if (ImGui::Checkbox("Flip Y##Sprite", &flipY))
					sprite->SetFlippedVertically(flipY);
				bool spriteSheetEnabled = sprite->IsSpriteSheetEnabled();
				if (ImGui::Checkbox("Sprite Sheet##Sprite", &spriteSheetEnabled))
					sprite->SetSpriteSheetEnabled(spriteSheetEnabled);
				if (spriteSheetEnabled)
				{
					int startFrame = sprite->GetSpriteSheetStartFrame();
					if (ImGui::DragInt("Start Frame##Sprite", &startFrame, 1.0f,
						0, 100000, "%d", ImGuiSliderFlags_AlwaysClamp))
						sprite->SetSpriteSheetStartFrame(startFrame);
					int frameCount = sprite->GetSpriteSheetFrameCount();
					if (ImGui::DragInt("Frame Count##Sprite", &frameCount, 1.0f,
						1, 100000, "%d", ImGuiSliderFlags_AlwaysClamp))
						sprite->SetSpriteSheetFrameCount(frameCount);
					int frameWidth = sprite->GetSpriteSheetFrameWidth();
					if (ImGui::DragInt("Frame Width (px)##Sprite", &frameWidth, 1.0f,
						1, 100000, "%d", ImGuiSliderFlags_AlwaysClamp))
						sprite->SetSpriteSheetFrameWidth(frameWidth);
					int frameHeight = sprite->GetSpriteSheetFrameHeight();
					if (ImGui::DragInt("Frame Height (px)##Sprite", &frameHeight, 1.0f,
						1, 100000, "%d", ImGuiSliderFlags_AlwaysClamp))
						sprite->SetSpriteSheetFrameHeight(frameHeight);
					float framesPerSecond = sprite->GetSpriteSheetFramesPerSecond();
					if (ImGui::DragFloat("Frames Per Second##Sprite", &framesPerSecond,
						0.1f, 0.1f, 240.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp))
						sprite->SetSpriteSheetFramesPerSecond(framesPerSecond);
					if (sprite->GetTextureWidth() > 0 && sprite->GetTextureHeight() > 0)
					{
						ImGui::TextDisabled("Texture: %d x %d px; available frames: %d",
							sprite->GetTextureWidth(), sprite->GetTextureHeight(),
							sprite->GetSpriteSheetFrameCapacity());
						if (sprite->IsSpriteSheetConfigurationValid())
							ImGui::TextDisabled("Animation range: %d-%d",
								sprite->GetSpriteSheetStartFrame(),
								sprite->GetSpriteSheetStartFrame() +
									sprite->GetSpriteSheetFrameCount() - 1);
						if (!sprite->IsSpriteSheetConfigurationValid())
							ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.30f, 1.0f),
								"Frame range or dimensions exceed the texture");
					}
				}
				ImGui::TextWrapped("Texture: %s",
					sprite->GetTexturePath().empty() ? "(none)" : sprite->GetTexturePath().c_str());
				if (ImGui::Button("Select Texture"))
				{
					const Project* project = ProjectManager::Get().GetLoadedProject();
					if (project)
					{
						texturePickerRoot = std::filesystem::path(project->properties.path).lexically_normal();
						texturePickerDirectory = texturePickerRoot;
						refreshTexturePicker = true;
						ImGui::OpenPopup("Select Sprite Texture");
					}
					else
						LOG_WARN("Open a project before selecting a sprite texture");
				}
				RenderFilePicker("Select Sprite Texture", "TexturePickerEntries", "No image files in this directory",
					texturePickerRoot, texturePickerDirectory, refreshTexturePicker, sprite->GetTexturePath(),
					IsSupportedTexture, [&sprite](const std::string& path) { sprite->SetTexturePath(path); });
				ImGui::SameLine();
				if (ImGui::Button("Remove Sprite"))
					object->RemoveComponent<KE::SpriteComponent>();
				if (script)
					ImGui::Separator();
			}

			if (script)
			{
				ImGui::TextUnformatted("Script Component");
				bool scriptEnabled = script->IsEnabled();
				if (ImGui::Checkbox("Enabled##Script", &scriptEnabled))
					script->SetEnabled(scriptEnabled);
				ImGui::TextWrapped("Script: %s",
					script->GetScriptPath().empty() ? "(none)" : script->GetScriptPath().c_str());
				if (ImGui::Button("Select Script"))
				{
					const Project* project = ProjectManager::Get().GetLoadedProject();
					if (project)
					{
						scriptPickerRoot = std::filesystem::path(project->properties.path).lexically_normal();
						refreshScriptPicker = true;
						ImGui::OpenPopup("Select Lua Script");
					}
					else
						LOG_WARN("Open a project before selecting a Lua script");
				}
				RenderScriptPicker(*script, scriptPickerRoot, scriptPickerScripts,
					scriptPickerError, refreshScriptPicker);
				ImGui::SameLine();
				if (ImGui::Button("Remove Script"))
					object->RemoveComponent<KE::ScriptComponent>();
				ImGui::TextDisabled("Scripts run only while the project is playing");
			}

			if (label)
			{
				if (sprite || script)
					ImGui::Separator();
				if (labelEditingScene != scene || labelEditingObjectId != object->GetId())
				{
					labelEditingScene = scene;
					labelEditingObjectId = object->GetId();
					std::strncpy(labelTextBuffer, label->GetText().c_str(), sizeof(labelTextBuffer) - 1);
					labelTextBuffer[sizeof(labelTextBuffer) - 1] = '\0';
				}

				ImGui::TextUnformatted("Label Component");
				bool labelEnabled = label->IsEnabled();
				if (ImGui::Checkbox("Enabled##Label", &labelEnabled))
					label->SetEnabled(labelEnabled);
				if (ImGui::InputTextMultiline("Text##Label", labelTextBuffer, sizeof(labelTextBuffer),
					ImVec2(-FLT_MIN, 60.0f)))
					label->SetText(labelTextBuffer);
				ImGui::TextWrapped("Font: %s",
					label->GetFontPath().empty() ? "(engine default)" : label->GetFontPath().c_str());
				if (ImGui::Button("Select Font"))
				{
					const Project* project = ProjectManager::Get().GetLoadedProject();
					if (project)
					{
						fontPickerRoot = std::filesystem::path(project->properties.path).lexically_normal();
						fontPickerDirectory = fontPickerRoot;
						refreshFontPicker = true;
						ImGui::OpenPopup("Select Label Font");
					}
					else
						LOG_WARN("Open a project before selecting a Label font");
				}
				RenderFilePicker("Select Label Font", "LabelFontPickerEntries", "No font files in this directory",
					fontPickerRoot, fontPickerDirectory, refreshFontPicker, label->GetFontPath(),
					IsSupportedFont, [&label](const std::string& path) { label->SetFontPath(path); });
				int labelFontSize = label->GetFontSize();
				if (ImGui::DragInt("Font Size##Label", &labelFontSize, 1.0f, 1, 512))
					label->SetFontSize(labelFontSize);
				glm::vec4 labelColor = label->GetColor();
				if (ImGui::ColorEdit4("Color##Label", &labelColor.x))
					label->SetColor(labelColor);
				if (ImGui::Button("Remove Label"))
					object->RemoveComponent<KE::LabelComponent>();
			}
			else
			{
				labelEditingObjectId = 0;
				labelEditingScene = nullptr;
			}

			if (audioStream)
			{
				if (sprite || script || label || camera)
					ImGui::Separator();
				ImGui::TextUnformatted("AudioStream Component");
				bool audioEnabled = audioStream->IsEnabled();
				if (ImGui::Checkbox("Enabled##AudioStream", &audioEnabled))
					audioStream->SetEnabled(audioEnabled);
				int playbackMode = audioStream->GetPlaybackMode() ==
					KE::AudioPlaybackMode::SoundEffect ? 1 : 0;
				const char* playbackModes[] = { "Music", "Sound Effect" };
				if (ImGui::Combo("Playback Mode##AudioStream", &playbackMode,
					playbackModes, IM_ARRAYSIZE(playbackModes)))
				{
					audioStream->SetPlaybackMode(playbackMode == 1
						? KE::AudioPlaybackMode::SoundEffect
						: KE::AudioPlaybackMode::Music);
				}
				if (ImGui::IsItemHovered())
					ImGui::SetTooltip(
						"Music streams one track; Sound Effect plays through a mixer channel "
						"and can overlap music and other effects");
				ImGui::TextWrapped("Audio: %s",
					audioStream->GetAudioPath().empty() ? "(none)" : audioStream->GetAudioPath().c_str());
				if (ImGui::Button("Select Audio"))
				{
					const Project* project = ProjectManager::Get().GetLoadedProject();
					if (project)
					{
						audioPickerRoot = std::filesystem::path(project->properties.path).lexically_normal();
						audioPickerDirectory = audioPickerRoot;
						refreshAudioPicker = true;
						ImGui::OpenPopup("Select Audio Stream");
					}
					else
						LOG_WARN("Open a project before selecting an AudioStream file");
				}
				RenderFilePicker("Select Audio Stream", "AudioStreamPickerEntries",
					"No supported audio files in this directory", audioPickerRoot, audioPickerDirectory,
					refreshAudioPicker, audioStream->GetAudioPath(),
					audioStream->GetPlaybackMode() == KE::AudioPlaybackMode::Music
						? IsSupportedAudio : IsSupportedSoundEffect,
					[&audioStream](const std::string& path) { audioStream->SetAudioPath(path); });
				bool looping = audioStream->IsLooping();
				if (ImGui::Checkbox("Loop##AudioStream", &looping))
					audioStream->SetLooping(looping);
				bool autoPlay = audioStream->IsAutoPlay();
				if (ImGui::Checkbox("Auto Play##AudioStream", &autoPlay))
					audioStream->SetAutoPlay(autoPlay);
				float volume = audioStream->GetVolume();
				if (ImGui::SliderFloat("Volume##AudioStream", &volume, 0.0f, 100.0f, "%.0f%%"))
					audioStream->SetVolume(volume);
				ImGui::TextDisabled("%s", audioStream->IsPlaying() ? "Playing" :
					autoPlay ? "Auto Play on start" : "Stopped");
				if (ImGui::Button("Remove AudioStream"))
					object->RemoveComponent<KE::AudioStreamComponent>();
			}

			if (mesh)
			{
				if (camera || sprite || script || label || audioStream)
					ImGui::Separator();
				ImGui::TextUnformatted("Mesh Component");
				bool meshEnabled = mesh->IsEnabled();
				if (ImGui::Checkbox("Enabled##Mesh", &meshEnabled))
					mesh->SetEnabled(meshEnabled);
				static const char* meshTypes[] = {
					"Cube", "Sphere", "Cylinder", "Capsule", "Plane", "Cone", "Torus"
				};
				int meshType = static_cast<int>(mesh->GetMeshType());
				if (ImGui::Combo("Geometry##Mesh", &meshType, meshTypes,
					IM_ARRAYSIZE(meshTypes)))
					mesh->SetMeshType(static_cast<KE::MeshType>(meshType));
				glm::vec3 meshColor = mesh->GetColor();
				if (ImGui::ColorEdit3("Color##Mesh", &meshColor.x))
					mesh->SetColor(meshColor);
				float meshOpacityPercent = mesh->GetOpacity() * 100.0f;
				if (ImGui::SliderFloat("Opacity##Mesh", &meshOpacityPercent,
					0.0f, 100.0f, "%.0f%%"))
					mesh->SetOpacity(meshOpacityPercent / 100.0f);
				if (ImGui::Button("Remove Mesh"))
					object->RemoveComponent<KE::MeshComponent>();
				if (scene && scene->GetMode() == KE::SceneMode::TwoD)
					ImGui::TextDisabled("Switch the scene to 3D or Hybrid to view this mesh");
				else if (mesh->GetOpacity() < 1.0f)
					ImGui::TextDisabled("Transparent meshes use component render order");
			}
		}

	private:
		static bool RenderVector3Input(const char* label, glm::vec3& value)
		{
			ImGui::TextUnformatted(label);
			ImGui::PushID(label);
			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(0.0f, 0.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
			if (!ImGui::BeginTable("Axes", 3, ImGuiTableFlags_SizingStretchSame |
				ImGuiTableFlags_NoPadOuterX | ImGuiTableFlags_NoPadInnerX))
			{
				ImGui::PopStyleVar(2);
				ImGui::PopID();
				return false;
			}

			static const char* axisLabels[] = { "X", "Y", "Z" };
			bool changed = false;
			for (int axis = 0; axis < 3; ++axis)
			{
				ImGui::TableNextColumn();
				ImGui::PushID(axis);
				ImGui::TextUnformatted(axisLabels[axis]);
				ImGui::SameLine(0.0f, 0.0f);
				ImGui::SetNextItemWidth(-FLT_MIN);
				changed |= ImGui::InputFloat("##Value", &value[axis], 0.0f, 0.0f, "%.3f");
				ImGui::PopID();
			}

			ImGui::EndTable();
			ImGui::PopStyleVar(2);
			ImGui::PopID();
			return changed;
		}

		static bool IsSupportedTexture(const std::filesystem::path& path)
		{
			std::string extension = path.extension().string();
			std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char character)
			{
				return static_cast<char>(std::tolower(character));
			});
			return extension == ".png" || extension == ".jpg" || extension == ".jpeg" ||
				extension == ".bmp" || extension == ".tga";
		}

		static bool IsSupportedFont(const std::filesystem::path& path)
		{
			std::string extension = path.extension().string();
			std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char character)
			{
				return static_cast<char>(std::tolower(character));
			});
			return extension == ".ttf" || extension == ".otf";
		}

		static bool IsSupportedAudio(const std::filesystem::path& path)
		{
			std::string extension = path.extension().string();
			std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char character)
			{
				return static_cast<char>(std::tolower(character));
			});
			return extension == ".wav" || extension == ".mp3" || extension == ".ogg" ||
				extension == ".flac" || extension == ".mid" || extension == ".midi";
		}

		static bool IsSupportedSoundEffect(const std::filesystem::path& path)
		{
			if (!IsSupportedAudio(path))
				return false;

			std::string extension = path.extension().string();
			std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char character)
			{
				return static_cast<char>(std::tolower(character));
			});
			return extension != ".mid" && extension != ".midi";
		}

		static void RenderScriptPicker(KE::ScriptComponent& script,
			const std::filesystem::path& root, std::vector<std::filesystem::path>& scripts,
			std::string& listingError, bool& refreshRequested)
		{
			if (!ImGui::IsPopupOpen("Select Lua Script"))
				return;

			ImGui::SetNextWindowSize(ImVec2(560.0f, 420.0f), ImGuiCond_Appearing);
			ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),
				ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
			if (!ImGui::BeginPopupModal("Select Lua Script", nullptr, ImGuiWindowFlags_NoResize))
				return;

			if (ImGui::Button("Refresh"))
				refreshRequested = true;
			ImGui::TextWrapped("%s", root.string().c_str());
			ImGui::Separator();

			if (refreshRequested)
			{
				scripts.clear();
				listingError.clear();
				std::error_code iteratorError;
				std::filesystem::recursive_directory_iterator iterator(
					root, std::filesystem::directory_options::skip_permission_denied, iteratorError);
				const std::filesystem::recursive_directory_iterator end;
				while (!iteratorError && iterator != end)
				{
					std::error_code entryError;
					if (iterator->is_directory(entryError))
					{
						std::string directoryName = iterator->path().filename().string();
						std::transform(directoryName.begin(), directoryName.end(), directoryName.begin(),
							[](unsigned char character) { return static_cast<char>(std::tolower(character)); });
						if (directoryName == "build" || directoryName == ".git")
							iterator.disable_recursion_pending();
					}
					else if (!entryError && iterator->is_regular_file(entryError) && !entryError)
					{
						std::string extension = iterator->path().extension().string();
						std::transform(extension.begin(), extension.end(), extension.begin(),
							[](unsigned char character) { return static_cast<char>(std::tolower(character)); });
						if (extension == ".lua")
							scripts.push_back(iterator->path());
					}

					if (entryError && listingError.empty())
						listingError = "Could not inspect script picker entry: " + entryError.message();
					iterator.increment(iteratorError);
				}
				if (iteratorError)
					listingError = "Could not enumerate project scripts: " + iteratorError.message();

				std::sort(scripts.begin(), scripts.end(), [&root](const auto& left, const auto& right)
				{
					return left.lexically_relative(root).generic_string() <
						right.lexically_relative(root).generic_string();
				});
				refreshRequested = false;
				if (!listingError.empty())
					LOG_ERROR(listingError);
			}

			if (!listingError.empty())
				ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s", listingError.c_str());

			ImGui::BeginChild("LuaScriptPickerEntries", ImVec2(530.0f, 290.0f), true);
			for (const auto& path : scripts)
			{
				const std::string relativePath = path.lexically_relative(root).generic_string();
				if (ImGui::Selectable(relativePath.c_str(), relativePath == script.GetScriptPath()))
				{
					script.SetScriptPath(relativePath);
					ImGui::CloseCurrentPopup();
				}
			}
			if (scripts.empty() && listingError.empty())
				ImGui::TextDisabled("No Lua scripts found in this project");
			ImGui::EndChild();

			if (ImGui::Button("Cancel"))
				ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}

		static bool IsWithinDirectory(const std::filesystem::path& root, const std::filesystem::path& path)
		{
			const std::filesystem::path relative = path.lexically_normal().lexically_relative(root.lexically_normal());
			if (relative.empty() || relative.is_absolute())
				return false;
			const auto first = relative.begin();
			return first == relative.end() || *first != "..";
		}

		template<typename SelectFile>
		static void RenderFilePicker(const char* popupName, const char* entriesName,
			const char* emptyMessage, const std::filesystem::path& root,
			std::filesystem::path& currentDirectory, bool& refreshRequested,
			const std::string& selectedPath, bool (*isSupported)(const std::filesystem::path&),
			SelectFile selectFile)
		{
			if (!ImGui::IsPopupOpen(popupName))
				return;

			ImGui::SetNextWindowSize(ImVec2(560.0f, 420.0f), ImGuiCond_Appearing);
			ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
			if (!ImGui::BeginPopupModal(popupName, nullptr, ImGuiWindowFlags_NoResize))
				return;

			std::filesystem::path nextDirectory;
			std::filesystem::path selectedFile;
			if (root.empty())
			{
				ImGui::TextDisabled("No project is open");
			}
			else
			{
				std::error_code directoryError;
				if (!IsWithinDirectory(root, currentDirectory) ||
					!std::filesystem::is_directory(currentDirectory, directoryError))
				{
					currentDirectory = root;
				}

				if (currentDirectory.lexically_normal() != root.lexically_normal())
				{
					if (ImGui::Button("Up"))
						currentDirectory = currentDirectory.parent_path();
					ImGui::SameLine();
				}
				if (ImGui::Button("Refresh"))
					refreshRequested = true;
				ImGui::TextWrapped("%s", currentDirectory.string().c_str());
				ImGui::Separator();

				static std::filesystem::path cachedDirectory;
				static std::vector<std::filesystem::path> cachedDirectories;
				static std::vector<std::filesystem::path> cachedFiles;
				static std::string listingError;
				static bool cacheIsValid = false;
				if (refreshRequested || !cacheIsValid || cachedDirectory != currentDirectory)
				{
					cachedDirectory = currentDirectory;
					cachedDirectories.clear();
					cachedFiles.clear();
					listingError.clear();

					std::error_code iteratorError;
					std::filesystem::directory_iterator iterator(currentDirectory, iteratorError);
					const std::filesystem::directory_iterator end;
					if (iteratorError)
						listingError = "Could not enumerate asset picker directory: " + iteratorError.message();
					while (!iteratorError && iterator != end)
					{
						std::error_code entryError;
						if (iterator->is_directory(entryError))
							cachedDirectories.push_back(iterator->path());
						else if (!entryError && iterator->is_regular_file(entryError) && !entryError &&
							isSupported(iterator->path()))
							cachedFiles.push_back(iterator->path());

						if (entryError && listingError.empty())
							listingError = "Could not inspect asset picker entry: " + entryError.message();
						iterator.increment(iteratorError);
					}
					if (iteratorError && listingError.empty())
						listingError = "Could not enumerate asset picker directory: " + iteratorError.message();

					const auto sortByName = [](const std::filesystem::path& left, const std::filesystem::path& right)
					{
						return left.filename().string() < right.filename().string();
					};
					std::sort(cachedDirectories.begin(), cachedDirectories.end(), sortByName);
					std::sort(cachedFiles.begin(), cachedFiles.end(), sortByName);
					cacheIsValid = true;
					refreshRequested = false;
					if (!listingError.empty())
						LOG_ERROR(listingError);
				}
				if (!listingError.empty())
					ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s", listingError.c_str());

				ImGui::BeginChild(entriesName, ImVec2(530.0f, 290.0f), true);
				for (const auto& directory : cachedDirectories)
				{
					const std::string label = "[Folder] " + directory.filename().string();
					if (ImGui::Selectable(label.c_str()))
						nextDirectory = directory;
				}
				for (const auto& file : cachedFiles)
				{
					const std::string fileName = file.filename().string();
					const std::filesystem::path relative = file.lexically_normal().lexically_relative(root.lexically_normal());
					if (ImGui::Selectable(fileName.c_str(), relative.generic_string() == selectedPath))
						selectedFile = file;
				}
				if (cachedDirectories.empty() && cachedFiles.empty() && listingError.empty())
					ImGui::TextDisabled("%s", emptyMessage);
				ImGui::EndChild();

				if (!nextDirectory.empty())
					currentDirectory = nextDirectory;
			}

			if (!selectedFile.empty())
			{
				const std::filesystem::path relative =
					selectedFile.lexically_normal().lexically_relative(root.lexically_normal());
				const std::string path = IsWithinDirectory(root, selectedFile)
					? relative.generic_string()
					: selectedFile.lexically_normal().string();
				selectFile(path);
				ImGui::CloseCurrentPopup();
			}
			if (ImGui::Button("Cancel"))
				ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
	};
}

#endif
