#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Scene/AudioStreamComponent.h"
#include "KingdomEngine/Scene/Camera2DComponent.h"
#include "KingdomEngine/Scene/Camera3DComponent.h"
#include "KingdomEngine/Scene/LabelComponent.h"
#include "KingdomEngine/Scene/MeshComponent.h"
#include "KingdomEngine/Scene/ScriptComponent.h"
#include "KingdomEngine/Scene/SpriteComponent.h"
#include "KingdomEngine/Core/Log.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <limits>
#include <unordered_set>

#include <glad/glad.h>
#include <rapidjson/document.h>
#include <rapidjson/error/en.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

namespace KE
{
	namespace
	{
		constexpr const char* SceneFormat = "KingdomEngineScene";
		constexpr unsigned SceneFormatVersion = 17;
		constexpr unsigned ComponentSceneFormatVersion = 2;
		constexpr unsigned ScriptSceneFormatVersion = 3;
		constexpr unsigned LabelSceneFormatVersion = 4;
		constexpr unsigned AudioStreamSceneFormatVersion = 5;
		constexpr unsigned AudioStreamPercentageVolumeSceneFormatVersion = 6;
		constexpr unsigned AudioStreamAutoPlaySceneFormatVersion = 6;
		constexpr unsigned SpritePixelsPerUnitSceneFormatVersion = 7;
		constexpr unsigned SpriteSheetSceneFormatVersion = 8;
		constexpr unsigned SpriteSheetStartFrameSceneFormatVersion = 9;
		constexpr unsigned SpriteFlipSceneFormatVersion = 10;
		constexpr unsigned AudioStreamPlaybackModeSceneFormatVersion = 11;
		constexpr unsigned Camera2DSceneFormatVersion = 12;
		constexpr unsigned SceneModeFormatVersion = 13;
		constexpr unsigned MeshSceneFormatVersion = 14;
		constexpr unsigned MeshOpacitySceneFormatVersion = 15;
		constexpr unsigned Camera3DSceneFormatVersion = 16;
		constexpr unsigned MeshTypeSceneFormatVersion = 17;
		constexpr unsigned LegacySceneFormatVersion = 1;
		constexpr unsigned MaxHierarchyDepth = 256;

		const char* MeshTypeName(MeshType type)
		{
			switch (type)
			{
			case MeshType::Cube: return "Cube";
			case MeshType::Sphere: return "Sphere";
			case MeshType::Cylinder: return "Cylinder";
			case MeshType::Capsule: return "Capsule";
			case MeshType::Plane: return "Plane";
			case MeshType::Cone: return "Cone";
			case MeshType::Torus: return "Torus";
			}
			return nullptr;
		}

		bool ParseMeshType(const rapidjson::Value& component, MeshType& output)
		{
			if (!component.HasMember("meshType") || !component["meshType"].IsString())
				return false;

			const std::string type(component["meshType"].GetString(),
				component["meshType"].GetStringLength());
			for (int index = static_cast<int>(MeshType::Cube);
				index <= static_cast<int>(MeshType::Torus); ++index)
			{
				const MeshType candidate = static_cast<MeshType>(index);
				if (type == MeshTypeName(candidate))
				{
					output = candidate;
					return true;
				}
			}
			return false;
		}

		template<typename Writer>
		void WriteVector3(Writer& writer, const char* name, const glm::vec3& value)
		{
			writer.Key(name);
			writer.StartArray();
			writer.Double(value.x);
			writer.Double(value.y);
			writer.Double(value.z);
			writer.EndArray();
		}

		template<typename Writer>
		void WriteVector4(Writer& writer, const char* name, const glm::vec4& value)
		{
			writer.Key(name);
			writer.StartArray();
			writer.Double(value.x);
			writer.Double(value.y);
			writer.Double(value.z);
			writer.Double(value.w);
			writer.EndArray();
		}

		template<typename Writer>
		void WriteGameObject(Writer& writer, const GameObject& object)
		{
			writer.StartObject();
			writer.Key("id");
			writer.Uint64(object.GetId());
			writer.Key("name");
			writer.String(object.GetName().c_str(), static_cast<rapidjson::SizeType>(object.GetName().size()));
			writer.Key("active");
			writer.Bool(object.IsActive());

			writer.Key("components");
			writer.StartArray();
			for (const auto& component : object.GetComponents())
			{
				if (const Transform* transform = dynamic_cast<const Transform*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("Transform");
					writer.Key("enabled");
					writer.Bool(transform->IsEnabled());
					WriteVector3(writer, "position", transform->position);
					WriteVector3(writer, "rotation", transform->rotation);
					WriteVector3(writer, "scale", transform->scale);
					writer.EndObject();
				}
				else if (const Camera2DComponent* camera =
					dynamic_cast<const Camera2DComponent*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("Camera2D");
					writer.Key("enabled");
					writer.Bool(camera->IsEnabled());
					writer.Key("current");
					writer.Bool(camera->IsCurrent());
					writer.Key("zoom");
					writer.Double(camera->GetZoom());
					writer.EndObject();
				}
				else if (const Camera3DComponent* camera =
					dynamic_cast<const Camera3DComponent*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("Camera3D");
					writer.Key("enabled");
					writer.Bool(camera->IsEnabled());
					writer.Key("current");
					writer.Bool(camera->IsCurrent());
					writer.Key("fieldOfView");
					writer.Double(camera->GetFieldOfView());
					writer.Key("nearClipPlane");
					writer.Double(camera->GetNearClipPlane());
					writer.Key("farClipPlane");
					writer.Double(camera->GetFarClipPlane());
					writer.EndObject();
				}
				else if (const MeshComponent* mesh =
					dynamic_cast<const MeshComponent*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("Mesh");
					writer.Key("enabled");
					writer.Bool(mesh->IsEnabled());
					WriteVector3(writer, "color", mesh->GetColor());
					writer.Key("opacity");
					writer.Double(mesh->GetOpacity());
					writer.Key("meshType");
					writer.String(MeshTypeName(mesh->GetMeshType()));
					writer.EndObject();
				}
				else if (const SpriteComponent* sprite = dynamic_cast<const SpriteComponent*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("Sprite");
					writer.Key("enabled");
					writer.Bool(sprite->IsEnabled());
					writer.Key("texturePath");
					writer.String(sprite->GetTexturePath().c_str(),
						static_cast<rapidjson::SizeType>(sprite->GetTexturePath().size()));
					writer.Key("pixelsPerUnit");
					writer.Double(sprite->GetPixelsPerUnit());
					writer.Key("flipX");
					writer.Bool(sprite->IsFlippedHorizontally());
					writer.Key("flipY");
					writer.Bool(sprite->IsFlippedVertically());
					writer.Key("spriteSheetEnabled");
					writer.Bool(sprite->IsSpriteSheetEnabled());
					writer.Key("spriteSheetFrameCount");
					writer.Int(sprite->GetSpriteSheetFrameCount());
					writer.Key("spriteSheetStartFrame");
					writer.Int(sprite->GetSpriteSheetStartFrame());
					writer.Key("spriteSheetFrameWidth");
					writer.Int(sprite->GetSpriteSheetFrameWidth());
					writer.Key("spriteSheetFrameHeight");
					writer.Int(sprite->GetSpriteSheetFrameHeight());
					writer.Key("spriteSheetFramesPerSecond");
					writer.Double(sprite->GetSpriteSheetFramesPerSecond());
					writer.EndObject();
				}
				else if (const ScriptComponent* script = dynamic_cast<const ScriptComponent*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("Script");
					writer.Key("enabled");
					writer.Bool(script->IsEnabled());
					writer.Key("scriptPath");
					writer.String(script->GetScriptPath().c_str(),
						static_cast<rapidjson::SizeType>(script->GetScriptPath().size()));
					writer.EndObject();
				}
				else if (const LabelComponent* label = dynamic_cast<const LabelComponent*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("Label");
					writer.Key("enabled");
					writer.Bool(label->IsEnabled());
					writer.Key("text");
					writer.String(label->GetText().c_str(),
						static_cast<rapidjson::SizeType>(label->GetText().size()));
					writer.Key("fontPath");
					writer.String(label->GetFontPath().c_str(),
						static_cast<rapidjson::SizeType>(label->GetFontPath().size()));
					writer.Key("fontSize");
					writer.Int(label->GetFontSize());
					WriteVector4(writer, "color", label->GetColor());
					writer.EndObject();
				}
				else if (const AudioStreamComponent* audioStream =
					dynamic_cast<const AudioStreamComponent*>(component.get()))
				{
					writer.StartObject();
					writer.Key("type");
					writer.String("AudioStream");
					writer.Key("enabled");
					writer.Bool(audioStream->IsEnabled());
					writer.Key("audioPath");
					writer.String(audioStream->GetAudioPath().c_str(),
						static_cast<rapidjson::SizeType>(audioStream->GetAudioPath().size()));
					writer.Key("playbackMode");
					writer.String(audioStream->GetPlaybackMode() ==
						AudioPlaybackMode::SoundEffect ? "SoundEffect" : "Music");
					writer.Key("looping");
					writer.Bool(audioStream->IsLooping());
					writer.Key("autoPlay");
					writer.Bool(audioStream->IsAutoPlay());
					writer.Key("volume");
					writer.Double(audioStream->GetVolume());
					writer.EndObject();
				}
			}
			writer.EndArray();

			writer.Key("children");
			writer.StartArray();
			for (const auto& child : object.GetChildren())
				WriteGameObject(writer, *child);
			writer.EndArray();
			writer.EndObject();
		}

		bool ReadVector3(const rapidjson::Value& object, const char* key, glm::vec3& output, std::string& error)
		{
			if (!object.HasMember(key) || !object[key].IsArray() || object[key].Size() != 3)
			{
				error = std::string("Expected a 3-number array for transform.") + key;
				return false;
			}

			float values[3];
			for (rapidjson::SizeType i = 0; i < 3; ++i)
			{
				if (!object[key][i].IsNumber())
				{
					error = std::string("Transform value is not numeric: ") + key;
					return false;
				}
				const double value = object[key][i].GetDouble();
				values[i] = static_cast<float>(value);
				if (!std::isfinite(value) || !std::isfinite(values[i]))
				{
					error = std::string("Transform value is not finite: ") + key;
					return false;
				}
			}

			output = glm::vec3(values[0], values[1], values[2]);
			return true;
		}

		bool ReadColor(const rapidjson::Value& object, const char* key, glm::vec4& output, std::string& error)
		{
			if (!object.HasMember(key) || !object[key].IsArray() || object[key].Size() != 4)
			{
				error = std::string("Expected a 4-number array for component ") + key;
				return false;
			}

			float values[4];
			for (rapidjson::SizeType i = 0; i < 4; ++i)
			{
				if (!object[key][i].IsNumber())
				{
					error = std::string("Component color value is not numeric: ") + key;
					return false;
				}
				const double value = object[key][i].GetDouble();
				values[i] = static_cast<float>(value);
				if (!std::isfinite(value) || !std::isfinite(values[i]) ||
					values[i] < 0.0f || values[i] > 1.0f)
				{
					error = std::string("Component color value is outside the [0, 1] range: ") + key;
					return false;
				}
			}

			output = glm::vec4(values[0], values[1], values[2], values[3]);
			return true;
		}
	}

	Scene::Scene(const std::string& sceneName)
		: name(sceneName)
		, mode(SceneMode::TwoD)
		, nextObjectId(1)
		, dirty(false)
	{
	}

	void Scene::SetName(const std::string& value)
	{
		if (name == value)
			return;

		name = value;
		MarkDirty();
	}

	void Scene::SetMode(SceneMode value)
	{
		if (value != SceneMode::TwoD && value != SceneMode::ThreeD &&
			value != SceneMode::Hybrid)
		{
			LOG_WARN("Ignoring unsupported scene mode");
			return;
		}

		if (mode == value)
			return;

		mode = value;
		MarkDirty();
	}

	GameObject* Scene::CreateObject(const std::string& objectName, ObjectId parentId)
	{
		if (nextObjectId == std::numeric_limits<ObjectId>::max())
			return nullptr;

		GameObject* parent = parentId == 0 ? nullptr : FindObject(parentId);
		if (parentId != 0 && !parent)
			return nullptr;

		std::unique_ptr<GameObject> object(new GameObject(this, nextObjectId++, objectName));
		GameObject* result = object.get();
		if (parent)
		{
			result->parent = parent;
			parent->children.push_back(std::move(object));
		}
		else
		{
			roots.push_back(std::move(object));
		}
		MarkDirty();
		return result;
	}

	GameObject* Scene::CloneObject(ObjectId objectId, ObjectId parentId)
	{
		const GameObject* source = FindObject(objectId);
		if (!source)
			return nullptr;

		GameObject* clone = CloneObjectFrom(*this, objectId, parentId);
		if (clone)
			clone->SetName(source->GetName() + " Copy");
		return clone;
	}

	GameObject* Scene::CloneObjectFrom(
		const Scene& sourceScene, ObjectId objectId, ObjectId parentId)
	{
		const GameObject* source = sourceScene.FindObject(objectId);
		GameObject* destinationParent = parentId == 0 ? nullptr : FindObject(parentId);
		if (!source || (parentId != 0 && !destinationParent))
			return nullptr;

		if (&sourceScene == this)
		{
			for (const GameObject* ancestor = destinationParent; ancestor;
				ancestor = ancestor->parent)
			{
				if (ancestor == source)
					return nullptr;
			}
		}

		auto cloneTree = [&](auto&& self, const GameObject& sourceObject,
			ObjectId newParentId, const std::string& newName) -> GameObject*
		{
			GameObject* clone = CreateObject(newName, newParentId);
			if (!clone)
				return nullptr;

			clone->SetActive(sourceObject.active);
			const Transform* sourceTransform = sourceObject.GetComponent<Transform>();
			if (!sourceTransform)
			{
				DestroyObject(clone->GetId());
				return nullptr;
			}

			Transform& targetTransform = clone->GetTransform();
			targetTransform.position = sourceTransform->position;
			targetTransform.rotation = sourceTransform->rotation;
			targetTransform.scale = sourceTransform->scale;
			targetTransform.SetEnabled(sourceTransform->IsEnabled());

			for (const auto& component : sourceObject.components)
			{
				if (dynamic_cast<const Transform*>(component.get()))
					continue;

				if (const Camera2DComponent* sourceCamera =
					dynamic_cast<const Camera2DComponent*>(component.get()))
				{
					Camera2DComponent* targetCamera =
						clone->AddComponent<Camera2DComponent>();
					targetCamera->SetZoom(sourceCamera->GetZoom());
					targetCamera->SetEnabled(sourceCamera->IsEnabled());
					if (&sourceScene != this && sourceCamera->IsCurrent() &&
						!GetCurrentCamera())
						targetCamera->SetCurrent(true);
				}
				else if (const Camera3DComponent* sourceCamera =
					dynamic_cast<const Camera3DComponent*>(component.get()))
				{
					Camera3DComponent* targetCamera =
						clone->AddComponent<Camera3DComponent>();
					targetCamera->SetFieldOfView(sourceCamera->GetFieldOfView());
					targetCamera->SetNearClipPlane(sourceCamera->GetNearClipPlane());
					targetCamera->SetFarClipPlane(sourceCamera->GetFarClipPlane());
					targetCamera->SetEnabled(sourceCamera->IsEnabled());
					if (&sourceScene != this && sourceCamera->IsCurrent() &&
						!GetCurrentCamera3D())
						targetCamera->SetCurrent(true);
				}
				else if (const MeshComponent* sourceMesh =
					dynamic_cast<const MeshComponent*>(component.get()))
				{
					MeshComponent* targetMesh = clone->AddComponent<MeshComponent>();
					targetMesh->SetColor(sourceMesh->GetColor());
					targetMesh->SetOpacity(sourceMesh->GetOpacity());
					targetMesh->SetMeshType(sourceMesh->GetMeshType());
					targetMesh->SetEnabled(sourceMesh->IsEnabled());
				}
				else if (const SpriteComponent* sourceSprite =
					dynamic_cast<const SpriteComponent*>(component.get()))
				{
					SpriteComponent* targetSprite = clone->AddComponent<SpriteComponent>();
					targetSprite->SetTexturePath(sourceSprite->GetTexturePath());
					targetSprite->SetPixelsPerUnit(sourceSprite->GetPixelsPerUnit());
					targetSprite->SetFlippedHorizontally(
						sourceSprite->IsFlippedHorizontally());
					targetSprite->SetFlippedVertically(
						sourceSprite->IsFlippedVertically());
					targetSprite->SetSpriteSheetFrameCount(
						sourceSprite->GetSpriteSheetFrameCount());
					targetSprite->SetSpriteSheetStartFrame(
						sourceSprite->GetSpriteSheetStartFrame());
					if (sourceSprite->GetSpriteSheetFrameWidth() > 0)
						targetSprite->SetSpriteSheetFrameWidth(
							sourceSprite->GetSpriteSheetFrameWidth());
					if (sourceSprite->GetSpriteSheetFrameHeight() > 0)
						targetSprite->SetSpriteSheetFrameHeight(
							sourceSprite->GetSpriteSheetFrameHeight());
					targetSprite->SetSpriteSheetFramesPerSecond(
						sourceSprite->GetSpriteSheetFramesPerSecond());
					targetSprite->SetSpriteSheetEnabled(
						sourceSprite->IsSpriteSheetEnabled());
					targetSprite->SetEnabled(sourceSprite->IsEnabled());
				}
				else if (const ScriptComponent* sourceScript =
					dynamic_cast<const ScriptComponent*>(component.get()))
				{
					ScriptComponent* targetScript = clone->AddComponent<ScriptComponent>();
					targetScript->SetScriptPath(sourceScript->GetScriptPath());
					targetScript->SetEnabled(sourceScript->IsEnabled());
				}
				else if (const LabelComponent* sourceLabel =
					dynamic_cast<const LabelComponent*>(component.get()))
				{
					LabelComponent* targetLabel = clone->AddComponent<LabelComponent>();
					targetLabel->SetText(sourceLabel->GetText());
					targetLabel->SetFontPath(sourceLabel->GetFontPath());
					targetLabel->SetFontSize(sourceLabel->GetFontSize());
					targetLabel->SetColor(sourceLabel->GetColor());
					targetLabel->SetEnabled(sourceLabel->IsEnabled());
				}
				else if (const AudioStreamComponent* sourceAudio =
					dynamic_cast<const AudioStreamComponent*>(component.get()))
				{
					AudioStreamComponent* targetAudio =
						clone->AddComponent<AudioStreamComponent>();
					targetAudio->SetPlaybackMode(sourceAudio->GetPlaybackMode());
					targetAudio->SetAudioPath(sourceAudio->GetAudioPath());
					targetAudio->SetLooping(sourceAudio->IsLooping());
					targetAudio->SetAutoPlay(sourceAudio->IsAutoPlay());
					targetAudio->SetVolume(sourceAudio->GetVolume());
					targetAudio->SetEnabled(sourceAudio->IsEnabled());
				}
			}

			for (const auto& child : sourceObject.children)
			{
				if (!self(self, *child, clone->GetId(), child->GetName()))
				{
					DestroyObject(clone->GetId());
					return nullptr;
				}
			}
			return clone;
		};

		return cloneTree(cloneTree, *source, parentId, source->GetName());
	}

	GameObject* Scene::DuplicateObject(ObjectId objectId)
	{
		const GameObject* source = FindObject(objectId);
		if (!source)
			return nullptr;

		const ObjectId parentId = source->GetParent()
			? source->GetParent()->GetId() : 0;
		std::size_t sourceIndex = 0;
		if (!GetSiblingIndex(objectId, sourceIndex))
			return nullptr;

		GameObject* duplicate = CloneObject(objectId, parentId);
		if (!duplicate)
			return nullptr;

		SetSiblingIndex(duplicate->GetId(), sourceIndex + 1);
		return duplicate;
	}

	bool Scene::DestroyObject(ObjectId objectId)
	{
		if (!DestroyInTree(roots, objectId))
			return false;

		MarkDirty();
		return true;
	}

	GameObject* Scene::FindObject(ObjectId objectId)
	{
		return FindInTree(roots, objectId);
	}

	const GameObject* Scene::FindObject(ObjectId objectId) const
	{
		return FindInTree(roots, objectId);
	}

	Camera2DComponent* Scene::GetCurrentCamera()
	{
		return const_cast<Camera2DComponent*>(
			static_cast<const Scene*>(this)->GetCurrentCamera());
	}

	const Camera2DComponent* Scene::GetCurrentCamera() const
	{
		auto findCamera = [&](auto&& self,
			const std::vector<std::unique_ptr<GameObject>>& objects) -> const Camera2DComponent*
		{
			for (const auto& object : objects)
			{
				if (!object->IsActive())
					continue;

				if (const Camera2DComponent* camera =
					object->GetComponent<Camera2DComponent>())
				{
					if (camera->IsEnabled() && camera->IsCurrent())
						return camera;
				}
				if (const Camera2DComponent* childCamera = self(self, object->children))
					return childCamera;
			}
			return nullptr;
		};
		return findCamera(findCamera, roots);
	}

	void Scene::SetCurrentCamera(Camera2DComponent* camera)
	{
		if (camera)
		{
			GameObject* object = camera->GetGameObject();
			if (!object || object->GetScene() != this ||
				FindObject(object->GetId()) != object)
			{
				LOG_WARN("Ignoring Camera2D selection from another scene");
				return;
			}
		}

		bool changed = false;
		auto updateCameras = [&](auto&& self,
			std::vector<std::unique_ptr<GameObject>>& objects) -> void
		{
			for (const auto& object : objects)
			{
				if (Camera2DComponent* existing =
					object->GetComponent<Camera2DComponent>())
				{
					const bool shouldBeCurrent = existing == camera;
					if (existing->IsCurrent() != shouldBeCurrent)
					{
						existing->SetCurrentUnchecked(shouldBeCurrent);
						changed = true;
					}
				}
				self(self, object->children);
			}
		};
		updateCameras(updateCameras, roots);
		if (changed)
			MarkDirty();
	}

	Camera3DComponent* Scene::GetCurrentCamera3D()
	{
		return const_cast<Camera3DComponent*>(
			static_cast<const Scene*>(this)->GetCurrentCamera3D());
	}

	const Camera3DComponent* Scene::GetCurrentCamera3D() const
	{
		auto findCamera = [&](auto&& self,
			const std::vector<std::unique_ptr<GameObject>>& objects) -> const Camera3DComponent*
		{
			for (const auto& object : objects)
			{
				if (!object->IsActive())
					continue;

				if (const Camera3DComponent* camera =
					object->GetComponent<Camera3DComponent>())
				{
					if (camera->IsEnabled() && camera->IsCurrent())
						return camera;
				}
				if (const Camera3DComponent* childCamera = self(self, object->children))
					return childCamera;
			}
			return nullptr;
		};
		return findCamera(findCamera, roots);
	}

	void Scene::SetCurrentCamera3D(Camera3DComponent* camera)
	{
		if (camera)
		{
			GameObject* object = camera->GetGameObject();
			if (!object || object->GetScene() != this ||
				FindObject(object->GetId()) != object)
			{
				LOG_WARN("Ignoring Camera3D selection from another scene");
				return;
			}
		}

		bool changed = false;
		auto updateCameras = [&](auto&& self,
			std::vector<std::unique_ptr<GameObject>>& objects) -> void
		{
			for (const auto& object : objects)
			{
				if (Camera3DComponent* existing =
					object->GetComponent<Camera3DComponent>())
				{
					const bool shouldBeCurrent = existing == camera;
					if (existing->IsCurrent() != shouldBeCurrent)
					{
						existing->SetCurrentUnchecked(shouldBeCurrent);
						changed = true;
					}
				}
				self(self, object->children);
			}
		};
		updateCameras(updateCameras, roots);
		if (changed)
			MarkDirty();
	}

	bool Scene::GetSiblingIndex(ObjectId objectId, std::size_t& index) const
	{
		return FindSiblingIndex(roots, objectId, index);
	}

	bool Scene::SetSiblingIndex(ObjectId objectId, std::size_t index)
	{
		if (!MoveToSiblingIndex(roots, objectId, index))
			return false;

		MarkDirty();
		return true;
	}

	GameObject* Scene::FindObjectByName(const std::string& objectName)
	{
		auto findByName = [&](auto&& self, std::vector<std::unique_ptr<GameObject>>& objects) -> GameObject*
		{
			for (auto& object : objects)
			{
				if (object->GetName() == objectName)
					return object.get();
				if (GameObject* child = self(self, object->children))
					return child;
			}
			return nullptr;
		};
		return findByName(findByName, roots);
	}

	void Scene::Update(float deltaTime)
	{
		std::vector<ObjectId> rootIds;
		rootIds.reserve(roots.size());
		for (const auto& object : roots)
			rootIds.push_back(object->GetId());
		for (ObjectId rootId : rootIds)
		{
			if (GameObject* object = FindObject(rootId))
				object->Update(deltaTime);
		}
	}

	void Scene::PrepareRenderResources()
	{
		for (const auto& object : roots)
			object->PrepareRender();
	}

	void Scene::Render(const glm::mat4& viewProjection, bool useDepthTesting)
	{
		const GLboolean depthTestEnabled = glIsEnabled(GL_DEPTH_TEST);
		GLint depthFunction = GL_LESS;
		glGetIntegerv(GL_DEPTH_FUNC, &depthFunction);
		if (useDepthTesting)
		{
			glEnable(GL_DEPTH_TEST);
			glDepthFunc(GL_LEQUAL);
		}
		else
			glDisable(GL_DEPTH_TEST);
		for (auto it = roots.rbegin(); it != roots.rend(); ++it)
			(*it)->Render(viewProjection, glm::mat4(1.0f));
		glDepthFunc(static_cast<GLenum>(depthFunction));
		if (depthTestEnabled)
			glEnable(GL_DEPTH_TEST);
		else
			glDisable(GL_DEPTH_TEST);
	}

	bool Scene::SaveToFile(const std::filesystem::path& path, std::string& error) const
	{
		error.clear();
		if (path.empty())
		{
			error = "Scene path is empty";
			return false;
		}

		const std::filesystem::path parentPath = path.parent_path();
		if (!parentPath.empty())
		{
			std::error_code filesystemError;
			std::filesystem::create_directories(parentPath, filesystemError);
			if (filesystemError)
			{
				error = "Could not create scene directory: " + filesystemError.message();
				return false;
			}
		}

		rapidjson::StringBuffer buffer;
		rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
		writer.StartObject();
		writer.Key("format");
		writer.String(SceneFormat);
		writer.Key("version");
		writer.Uint(SceneFormatVersion);
		writer.Key("name");
		writer.String(name.c_str(), static_cast<rapidjson::SizeType>(name.size()));
		writer.Key("mode");
		switch (mode)
		{
		case SceneMode::TwoD: writer.String("2D"); break;
		case SceneMode::ThreeD: writer.String("3D"); break;
		case SceneMode::Hybrid: writer.String("Hybrid"); break;
		}
		writer.Key("objects");
		writer.StartArray();
		for (const auto& object : roots)
			WriteGameObject(writer, *object);
		writer.EndArray();
		writer.EndObject();

		std::ofstream output(path, std::ios::binary | std::ios::trunc);
		if (!output)
		{
			error = "Could not open scene for writing: " + path.string();
			return false;
		}
		output.write(buffer.GetString(), static_cast<std::streamsize>(buffer.GetSize()));
		output.flush();
		if (!output.good())
		{
			error = "Could not write scene: " + path.string();
			return false;
		}
		return true;
	}

	std::unique_ptr<Scene> Scene::LoadFromFile(const std::filesystem::path& path, std::string& error)
	{
		error.clear();
		std::ifstream input(path, std::ios::binary);
		if (!input)
		{
			error = "Could not open scene: " + path.string();
			return nullptr;
		}

		const std::string contents((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
		if (input.bad())
		{
			error = "Could not read scene: " + path.string();
			return nullptr;
		}

		rapidjson::Document document;
		document.Parse(contents.data(), contents.size());
		if (document.HasParseError())
		{
			error = "Invalid scene JSON at byte " + std::to_string(document.GetErrorOffset()) +
				": " + rapidjson::GetParseError_En(document.GetParseError());
			return nullptr;
		}
		if (!document.IsObject() ||
			!document.HasMember("format") || !document["format"].IsString() ||
			std::string(document["format"].GetString()) != SceneFormat ||
			!document.HasMember("version") || !document["version"].IsUint() ||
			!document.HasMember("name") || !document["name"].IsString() ||
			!document.HasMember("objects") || !document["objects"].IsArray())
		{
			error = "Scene has missing, invalid, or unsupported metadata";
			return nullptr;
		}

		const unsigned formatVersion = document["version"].GetUint();
		if (formatVersion < LegacySceneFormatVersion || formatVersion > SceneFormatVersion)
		{
			error = "Scene has missing, invalid, or unsupported metadata";
			return nullptr;
		}

		SceneMode sceneMode = SceneMode::TwoD;
		if (formatVersion >= SceneModeFormatVersion)
		{
			if (!document.HasMember("mode") || !document["mode"].IsString())
			{
				error = "Scene has missing or invalid mode";
				return nullptr;
			}
			const std::string modeValue(
				document["mode"].GetString(), document["mode"].GetStringLength());
			if (modeValue == "2D")
				sceneMode = SceneMode::TwoD;
			else if (modeValue == "3D")
				sceneMode = SceneMode::ThreeD;
			else if (modeValue == "Hybrid")
				sceneMode = SceneMode::Hybrid;
			else
			{
				error = "Scene has an unsupported mode: " + modeValue;
				return nullptr;
			}
		}

		std::unique_ptr<Scene> scene(new Scene(std::string(
			document["name"].GetString(), document["name"].GetStringLength())));
		scene->mode = sceneMode;
		std::unordered_set<ObjectId> objectIds;
		auto readObject = [&](const rapidjson::Value& source, GameObject* parent, unsigned depth, auto&& self) -> bool
		{
			if (depth > MaxHierarchyDepth)
			{
				error = "Scene hierarchy exceeds the maximum supported depth";
				return false;
			}
			if (!source.IsObject() ||
				!source.HasMember("id") || !source["id"].IsUint64() ||
				!source.HasMember("name") || !source["name"].IsString() ||
				!source.HasMember("active") || !source["active"].IsBool() ||
				(formatVersion == LegacySceneFormatVersion &&
					(!source.HasMember("transform") || !source["transform"].IsObject())) ||
				(formatVersion >= ComponentSceneFormatVersion &&
					(!source.HasMember("components") || !source["components"].IsArray())) ||
				!source.HasMember("children") || !source["children"].IsArray())
			{
				error = "Scene object has missing or invalid fields";
				return false;
			}

			const ObjectId objectId = source["id"].GetUint64();
			if (objectId == 0 || objectId == std::numeric_limits<ObjectId>::max() ||
				!objectIds.insert(objectId).second)
			{
				error = "Scene contains an invalid or duplicate object ID";
				return false;
			}

			std::unique_ptr<GameObject> object(new GameObject(scene.get(), objectId,
				std::string(source["name"].GetString(), source["name"].GetStringLength())));
			object->active = source["active"].GetBool();
			if (formatVersion == LegacySceneFormatVersion)
			{
				Transform* transform = object->GetComponent<Transform>();
				if (!ReadVector3(source["transform"], "position", transform->position, error) ||
					!ReadVector3(source["transform"], "rotation", transform->rotation, error) ||
					!ReadVector3(source["transform"], "scale", transform->scale, error))
					return false;
			}
			else
			{
				bool hasTransform = false;
				bool hasCamera = false;
				bool hasCamera3D = false;
				bool hasMesh = false;
				bool hasSprite = false;
				bool hasScript = false;
				bool hasLabel = false;
				bool hasAudioStream = false;
				for (const auto& component : source["components"].GetArray())
				{
					if (!component.IsObject() ||
						!component.HasMember("type") || !component["type"].IsString() ||
						!component.HasMember("enabled") || !component["enabled"].IsBool())
					{
						error = "Scene component has missing or invalid fields";
						return false;
					}

					const std::string type(component["type"].GetString(), component["type"].GetStringLength());
					if (type == "Transform")
					{
						if (hasTransform)
						{
							error = "Scene object contains more than one Transform component";
							return false;
						}
						hasTransform = true;

						Transform* transform = object->GetComponent<Transform>();
						if (!ReadVector3(component, "position", transform->position, error) ||
							!ReadVector3(component, "rotation", transform->rotation, error) ||
							!ReadVector3(component, "scale", transform->scale, error))
							return false;
						transform->SetEnabled(component["enabled"].GetBool());
					}
					else if (type == "Camera2D" &&
						formatVersion >= Camera2DSceneFormatVersion)
					{
						if (hasCamera ||
							!component.HasMember("current") ||
							!component["current"].IsBool() ||
							!component.HasMember("zoom") ||
							!component["zoom"].IsNumber())
						{
							error = "Scene Camera2D component has missing or invalid fields";
							return false;
						}

						const double zoomValue = component["zoom"].GetDouble();
						const float zoom = static_cast<float>(zoomValue);
						if (!std::isfinite(zoomValue) || !std::isfinite(zoom) ||
							zoom < 0.05f || zoom > 50.0f)
						{
							error = "Scene Camera2D zoom must be between 0.05 and 50";
							return false;
						}

						hasCamera = true;
						Camera2DComponent* camera =
							object->AddComponent<Camera2DComponent>();
						camera->SetZoom(zoom);
						camera->SetEnabled(component["enabled"].GetBool());
						camera->SetCurrentUnchecked(component["current"].GetBool());
					}
					else if (type == "Camera3D" &&
						formatVersion >= Camera3DSceneFormatVersion)
					{
						if (hasCamera3D ||
							!component.HasMember("current") ||
							!component["current"].IsBool() ||
							!component.HasMember("fieldOfView") ||
							!component["fieldOfView"].IsNumber() ||
							!component.HasMember("nearClipPlane") ||
							!component["nearClipPlane"].IsNumber() ||
							!component.HasMember("farClipPlane") ||
							!component["farClipPlane"].IsNumber())
						{
							error = "Scene Camera3D component has missing or invalid fields";
							return false;
						}

						const double fieldOfViewValue =
							component["fieldOfView"].GetDouble();
						const double nearClipValue =
							component["nearClipPlane"].GetDouble();
						const double farClipValue =
							component["farClipPlane"].GetDouble();
						const float fieldOfView =
							static_cast<float>(fieldOfViewValue);
						const float nearClip = static_cast<float>(nearClipValue);
						const float farClip = static_cast<float>(farClipValue);
						if (!std::isfinite(fieldOfViewValue) ||
							!std::isfinite(nearClipValue) ||
							!std::isfinite(farClipValue) ||
							!std::isfinite(fieldOfView) ||
							!std::isfinite(nearClip) ||
							!std::isfinite(farClip) ||
							fieldOfView < 1.0f || fieldOfView > 179.0f ||
							nearClip < 0.001f ||
							farClip <= nearClip + 0.001f ||
							farClip > 1000000.0f)
						{
							error = "Scene Camera3D has invalid projection values";
							return false;
						}

						hasCamera3D = true;
						Camera3DComponent* camera =
							object->AddComponent<Camera3DComponent>();
						camera->SetFieldOfView(fieldOfView);
						camera->SetNearClipPlane(nearClip);
						camera->SetFarClipPlane(farClip);
						camera->SetEnabled(component["enabled"].GetBool());
						camera->SetCurrentUnchecked(component["current"].GetBool());
					}
					else if (type == "Mesh" &&
						formatVersion >= MeshSceneFormatVersion)
					{
						if (hasMesh)
						{
							error = "Scene object contains more than one Mesh component";
							return false;
						}

						glm::vec3 color;
						if (!ReadVector3(component, "color", color, error))
							return false;
						float opacity = 1.0f;
						MeshType meshType = MeshType::Cube;
						if (formatVersion >= MeshTypeSceneFormatVersion &&
							!ParseMeshType(component, meshType))
						{
							error = "Scene Mesh geometry type is missing or invalid";
							return false;
						}
						if (formatVersion >= MeshOpacitySceneFormatVersion)
						{
							if (!component.HasMember("opacity") ||
								!component["opacity"].IsNumber())
							{
								error = "Scene Mesh opacity is missing or invalid";
								return false;
							}
							const double opacityValue = component["opacity"].GetDouble();
							opacity = static_cast<float>(opacityValue);
							if (!std::isfinite(opacityValue) || !std::isfinite(opacity) ||
								opacity < 0.0f || opacity > 1.0f)
							{
								error = "Scene Mesh opacity must be between 0 and 1";
								return false;
							}
						}
						if (color.x < 0.0f || color.x > 1.0f ||
							color.y < 0.0f || color.y > 1.0f ||
							color.z < 0.0f || color.z > 1.0f)
						{
							error = "Scene Mesh color values must be between 0 and 1";
							return false;
						}

						hasMesh = true;
						MeshComponent* mesh = object->AddComponent<MeshComponent>();
						mesh->SetColor(color);
						mesh->SetOpacity(opacity);
						mesh->SetMeshType(meshType);
						mesh->SetEnabled(component["enabled"].GetBool());
					}
					else if (type == "Sprite")
					{
						const bool hasSpriteSheetFields =
							component.HasMember("spriteSheetEnabled") &&
							component["spriteSheetEnabled"].IsBool() &&
							component.HasMember("spriteSheetFrameCount") &&
							component["spriteSheetFrameCount"].IsInt() &&
							component.HasMember("spriteSheetFrameWidth") &&
							component["spriteSheetFrameWidth"].IsInt() &&
							component.HasMember("spriteSheetFrameHeight") &&
							component["spriteSheetFrameHeight"].IsInt() &&
							component.HasMember("spriteSheetFramesPerSecond") &&
							component["spriteSheetFramesPerSecond"].IsNumber();
						const bool hasSpriteSheetStartFrame =
							component.HasMember("spriteSheetStartFrame") &&
							component["spriteSheetStartFrame"].IsInt();
						const bool hasSpriteFlipFields =
							component.HasMember("flipX") && component["flipX"].IsBool() &&
							component.HasMember("flipY") && component["flipY"].IsBool();
						if (hasSprite || !component.HasMember("texturePath") ||
							!component["texturePath"].IsString() ||
							(component.HasMember("pixelsPerUnit") &&
								!component["pixelsPerUnit"].IsNumber()) ||
							(formatVersion >= SpritePixelsPerUnitSceneFormatVersion &&
								(!component.HasMember("pixelsPerUnit") ||
									!component["pixelsPerUnit"].IsNumber())) ||
							(formatVersion >= SpriteSheetSceneFormatVersion &&
								!hasSpriteSheetFields) ||
							(formatVersion >= SpriteSheetStartFrameSceneFormatVersion &&
								!hasSpriteSheetStartFrame) ||
							(formatVersion >= SpriteFlipSceneFormatVersion &&
								!hasSpriteFlipFields))
						{
							error = "Scene Sprite component has missing or invalid fields";
							return false;
						}
						double pixelsPerUnitValue = component.HasMember("pixelsPerUnit")
							? component["pixelsPerUnit"].GetDouble()
							: 100.0;
						if (!std::isfinite(pixelsPerUnitValue) || pixelsPerUnitValue <= 0.0 ||
							pixelsPerUnitValue > 100000.0)
						{
							error = "Scene Sprite pixels per unit must be greater than zero and at most 100000";
							return false;
						}
						const bool spriteSheetEnabled =
							formatVersion >= SpriteSheetSceneFormatVersion &&
							component["spriteSheetEnabled"].GetBool();
						const int spriteSheetFrameCount =
							formatVersion >= SpriteSheetSceneFormatVersion
								? component["spriteSheetFrameCount"].GetInt() : 1;
						const int spriteSheetStartFrame =
							formatVersion >= SpriteSheetStartFrameSceneFormatVersion
								? component["spriteSheetStartFrame"].GetInt() : 0;
						const int spriteSheetFrameWidth =
							formatVersion >= SpriteSheetSceneFormatVersion
								? component["spriteSheetFrameWidth"].GetInt() : 0;
						const int spriteSheetFrameHeight =
							formatVersion >= SpriteSheetSceneFormatVersion
								? component["spriteSheetFrameHeight"].GetInt() : 0;
						const double spriteSheetFramesPerSecond =
							formatVersion >= SpriteSheetSceneFormatVersion
								? component["spriteSheetFramesPerSecond"].GetDouble() : 12.0;
						const float spriteSheetFramesPerSecondFloat =
							static_cast<float>(spriteSheetFramesPerSecond);
						const bool flipX = formatVersion >= SpriteFlipSceneFormatVersion &&
							component["flipX"].GetBool();
						const bool flipY = formatVersion >= SpriteFlipSceneFormatVersion &&
							component["flipY"].GetBool();
						if (spriteSheetFrameCount < 1 || spriteSheetFrameCount > 100000 ||
							spriteSheetStartFrame < 0 || spriteSheetStartFrame > 100000 ||
							spriteSheetFrameWidth < 0 || spriteSheetFrameWidth > 100000 ||
							spriteSheetFrameHeight < 0 || spriteSheetFrameHeight > 100000 ||
							(spriteSheetEnabled &&
								(spriteSheetFrameWidth == 0 || spriteSheetFrameHeight == 0)) ||
							!std::isfinite(spriteSheetFramesPerSecond) ||
							!std::isfinite(spriteSheetFramesPerSecondFloat) ||
							spriteSheetFramesPerSecondFloat <= 0.0f ||
							spriteSheetFramesPerSecondFloat > 240.0f)
						{
							error = "Scene Sprite Sheet settings are outside the supported range";
							return false;
						}
						hasSprite = true;

						SpriteComponent* sprite = object->AddComponent<SpriteComponent>();
						sprite->SetTexturePath(std::string(
							component["texturePath"].GetString(),
							component["texturePath"].GetStringLength()));
						sprite->SetPixelsPerUnit(static_cast<float>(pixelsPerUnitValue));
						sprite->SetFlippedHorizontally(flipX);
						sprite->SetFlippedVertically(flipY);
						sprite->SetSpriteSheetFrameCount(spriteSheetFrameCount);
						sprite->SetSpriteSheetStartFrame(spriteSheetStartFrame);
						if (spriteSheetFrameWidth > 0)
							sprite->SetSpriteSheetFrameWidth(spriteSheetFrameWidth);
						if (spriteSheetFrameHeight > 0)
							sprite->SetSpriteSheetFrameHeight(spriteSheetFrameHeight);
						sprite->SetSpriteSheetFramesPerSecond(spriteSheetFramesPerSecondFloat);
						sprite->SetSpriteSheetEnabled(spriteSheetEnabled);
						sprite->SetEnabled(component["enabled"].GetBool());
					}
					else if (type == "Script" && formatVersion >= ScriptSceneFormatVersion)
					{
						if (hasScript || !component.HasMember("scriptPath") ||
							!component["scriptPath"].IsString())
						{
							error = "Scene Script component has missing or invalid fields";
							return false;
						}
						hasScript = true;

						ScriptComponent* script = object->AddComponent<ScriptComponent>();
						script->SetScriptPath(std::string(
							component["scriptPath"].GetString(),
							component["scriptPath"].GetStringLength()));
						script->SetEnabled(component["enabled"].GetBool());
					}
					else if (type == "Label" && formatVersion >= LabelSceneFormatVersion)
					{
						if (hasLabel ||
							!component.HasMember("text") || !component["text"].IsString() ||
							!component.HasMember("fontPath") || !component["fontPath"].IsString() ||
							!component.HasMember("fontSize") || !component["fontSize"].IsInt() ||
							component["fontSize"].GetInt() < 1 || component["fontSize"].GetInt() > 512)
						{
							error = "Scene Label component has missing or invalid fields";
							return false;
						}

						glm::vec4 labelColor;
						if (!ReadColor(component, "color", labelColor, error))
							return false;
						hasLabel = true;

						LabelComponent* label = object->AddComponent<LabelComponent>();
						label->SetText(std::string(
							component["text"].GetString(), component["text"].GetStringLength()));
						label->SetFontPath(std::string(
							component["fontPath"].GetString(), component["fontPath"].GetStringLength()));
						label->SetFontSize(component["fontSize"].GetInt());
						label->SetColor(labelColor);
						label->SetEnabled(component["enabled"].GetBool());
					}
					else if (type == "AudioStream" && formatVersion >= AudioStreamSceneFormatVersion)
					{
						bool hasPlaybackMode = false;
						if (component.HasMember("playbackMode") &&
							component["playbackMode"].IsString())
						{
							const std::string playbackMode(
								component["playbackMode"].GetString(),
								component["playbackMode"].GetStringLength());
							hasPlaybackMode = playbackMode == "Music" ||
								playbackMode == "SoundEffect";
						}
						if (hasAudioStream ||
							!component.HasMember("audioPath") || !component["audioPath"].IsString() ||
							!component.HasMember("looping") || !component["looping"].IsBool() ||
							!component.HasMember("volume") || !component["volume"].IsNumber() ||
							(formatVersion >= AudioStreamAutoPlaySceneFormatVersion &&
								(!component.HasMember("autoPlay") || !component["autoPlay"].IsBool())) ||
							(formatVersion >= AudioStreamPlaybackModeSceneFormatVersion &&
								!hasPlaybackMode))
						{
							error = "Scene AudioStream component has missing or invalid fields";
							return false;
						}

						double volumeValue = component["volume"].GetDouble();
						if (formatVersion < AudioStreamPercentageVolumeSceneFormatVersion)
							volumeValue *= 100.0;
						const float volume = static_cast<float>(volumeValue);
						if (!std::isfinite(volumeValue) || !std::isfinite(volume) ||
							volume < 0.0f || volume > 100.0f)
						{
							error = "Scene AudioStream volume must be between 0 and 100";
							return false;
						}
						hasAudioStream = true;

						AudioStreamComponent* audioStream = object->AddComponent<AudioStreamComponent>();
						AudioPlaybackMode playbackMode = AudioPlaybackMode::Music;
						if (formatVersion >= AudioStreamPlaybackModeSceneFormatVersion &&
							std::string(
								component["playbackMode"].GetString(),
								component["playbackMode"].GetStringLength()) == "SoundEffect")
							playbackMode = AudioPlaybackMode::SoundEffect;
						audioStream->SetPlaybackMode(playbackMode);
						audioStream->SetAudioPath(std::string(
							component["audioPath"].GetString(), component["audioPath"].GetStringLength()));
						audioStream->SetLooping(component["looping"].GetBool());
						audioStream->SetAutoPlay(formatVersion >= AudioStreamAutoPlaySceneFormatVersion
							? component["autoPlay"].GetBool()
							: true);
						audioStream->SetVolume(volume);
						audioStream->SetEnabled(component["enabled"].GetBool());
					}
					else
					{
						error = "Scene contains an unsupported component type: " + type;
						return false;
					}
				}

				if (!hasTransform)
				{
					error = "Scene object is missing its Transform component";
					return false;
				}
			}

			GameObject* objectPointer = object.get();
			if (parent)
			{
				objectPointer->parent = parent;
				parent->children.push_back(std::move(object));
			}
			else
			{
				scene->roots.push_back(std::move(object));
			}
			scene->nextObjectId = std::max(scene->nextObjectId, objectId + 1);

			for (const auto& child : source["children"].GetArray())
			{
				if (!self(child, objectPointer, depth + 1, self))
					return false;
			}
			return true;
		};

		for (const auto& object : document["objects"].GetArray())
		{
			if (!readObject(object, nullptr, 0, readObject))
				return nullptr;
		}

		Camera2DComponent* firstCurrentCamera = nullptr;
		auto findCurrentCamera = [&](auto&& self,
			std::vector<std::unique_ptr<GameObject>>& objects) -> void
		{
			for (const auto& object : objects)
			{
				if (!firstCurrentCamera)
				{
					Camera2DComponent* camera =
						object->GetComponent<Camera2DComponent>();
					if (camera && camera->IsCurrent())
						firstCurrentCamera = camera;
				}
				self(self, object->children);
			}
		};
		findCurrentCamera(findCurrentCamera, scene->roots);
		if (firstCurrentCamera)
			scene->SetCurrentCamera(firstCurrentCamera);

		Camera3DComponent* firstCurrentCamera3D = nullptr;
		auto findCurrentCamera3D = [&](auto&& self,
			std::vector<std::unique_ptr<GameObject>>& objects) -> void
		{
			for (const auto& object : objects)
			{
				if (!firstCurrentCamera3D)
				{
					Camera3DComponent* camera =
						object->GetComponent<Camera3DComponent>();
					if (camera && camera->IsCurrent())
						firstCurrentCamera3D = camera;
				}
				self(self, object->children);
			}
		};
		findCurrentCamera3D(findCurrentCamera3D, scene->roots);
		if (firstCurrentCamera3D)
			scene->SetCurrentCamera3D(firstCurrentCamera3D);

		scene->dirty = false;
		return scene;
	}

	GameObject* Scene::FindInTree(const std::vector<std::unique_ptr<GameObject>>& objects, ObjectId objectId)
	{
		for (const auto& object : objects)
		{
			if (object->id == objectId)
				return object.get();
			if (GameObject* child = FindInTree(object->children, objectId))
				return child;
		}
		return nullptr;
	}

	const GameObject* Scene::FindInTree(const std::vector<std::unique_ptr<GameObject>>& objects, ObjectId objectId) const
	{
		for (const auto& object : objects)
		{
			if (object->id == objectId)
				return object.get();
			if (const GameObject* child = FindInTree(object->children, objectId))
				return child;
		}
		return nullptr;
	}

	bool Scene::FindSiblingIndex(
		const std::vector<std::unique_ptr<GameObject>>& objects,
		ObjectId objectId, std::size_t& index)
	{
		for (std::size_t currentIndex = 0; currentIndex < objects.size(); ++currentIndex)
		{
			const GameObject& object = *objects[currentIndex];
			if (object.id == objectId)
			{
				index = currentIndex;
				return true;
			}
			if (FindSiblingIndex(object.children, objectId, index))
				return true;
		}
		return false;
	}

	bool Scene::MoveToSiblingIndex(
		std::vector<std::unique_ptr<GameObject>>& objects,
		ObjectId objectId, std::size_t index)
	{
		for (auto it = objects.begin(); it != objects.end(); ++it)
		{
			if ((*it)->id == objectId)
			{
				const std::size_t currentIndex = static_cast<std::size_t>(
					std::distance(objects.begin(), it));
				const std::size_t targetIndex = std::min(index, objects.size() - 1);
				if (currentIndex == targetIndex)
					return false;

				std::unique_ptr<GameObject> moving = std::move(*it);
				objects.erase(it);
				objects.insert(objects.begin() + targetIndex, std::move(moving));
				return true;
			}
			if (MoveToSiblingIndex((*it)->children, objectId, index))
				return true;
		}
		return false;
	}

	bool Scene::DestroyInTree(std::vector<std::unique_ptr<GameObject>>& objects, ObjectId objectId)
	{
		for (auto it = objects.begin(); it != objects.end(); ++it)
		{
			if ((*it)->id == objectId)
			{
				objects.erase(it);
				return true;
			}
			if (DestroyInTree((*it)->children, objectId))
				return true;
		}
		return false;
	}
}
