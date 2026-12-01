#include "KingdomEngine/Scene/ScriptComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Core/Input.h"
#include "KingdomEngine/Scene/AudioStreamComponent.h"
#include "KingdomEngine/Scene/Component.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/LabelComponent.h"
#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Scene/SpriteComponent.h"
#include "KingdomEngine/Scene/Transform.h"

#include <filesystem>
#include <limits>

#include <lua.hpp>

namespace KE
{
	namespace
	{
		const char* GameObjectMetatable = "KingdomEngine.GameObject";
		const char* ComponentMetatable = "KingdomEngine.Component";

		enum class LuaComponentKind
		{
			Transform,
			Sprite,
			Label,
			AudioStream
		};

		struct LuaGameObjectHandle
		{
			Scene* scene;
			ObjectId id;
		};

		struct LuaComponentHandle
		{
			Scene* scene;
			ObjectId id;
			LuaComponentKind kind;
		};

		LuaGameObjectHandle* CheckGameObjectHandle(lua_State* state)
		{
			return static_cast<LuaGameObjectHandle*>(luaL_checkudata(state, 1, GameObjectMetatable));
		}

		LuaComponentHandle* CheckComponentHandle(lua_State* state)
		{
			return static_cast<LuaComponentHandle*>(luaL_checkudata(state, 1, ComponentMetatable));
		}

		GameObject* ResolveGameObject(lua_State* state, LuaGameObjectHandle* handle)
		{
			GameObject* object = handle->scene ? handle->scene->FindObject(handle->id) : nullptr;
			if (!object)
				luaL_error(state, "GameObject no longer exists");
			return object;
		}

		GameObject* ResolveGameObject(lua_State* state, Scene* scene, ObjectId id)
		{
			GameObject* object = scene ? scene->FindObject(id) : nullptr;
			if (!object)
			{
				luaL_error(state, "GameObject no longer exists");
				return nullptr;
			}
			return object;
		}

		Component* FindComponent(GameObject* object, LuaComponentKind kind)
		{
			switch (kind)
			{
			case LuaComponentKind::Transform:
				return object->GetComponent<Transform>();
			case LuaComponentKind::Sprite:
				return object->GetComponent<SpriteComponent>();
			case LuaComponentKind::Label:
				return object->GetComponent<LabelComponent>();
			case LuaComponentKind::AudioStream:
				return object->GetComponent<AudioStreamComponent>();
			}
			return nullptr;
		}

		Component* ResolveComponent(lua_State* state, LuaComponentHandle* handle)
		{
			GameObject* object = ResolveGameObject(state, handle->scene, handle->id);
			Component* component = FindComponent(object, handle->kind);
			if (!component)
			{
				luaL_error(state, "GameObject component no longer exists");
				return nullptr;
			}
			return component;
		}

		template<typename T>
		T* ResolveTypedComponent(
			lua_State* state, LuaComponentHandle* handle, LuaComponentKind expectedKind)
		{
			if (handle->kind != expectedKind)
			{
				luaL_error(state, "method is not available for this component type");
				return nullptr;
			}
			return static_cast<T*>(ResolveComponent(state, handle));
		}

		void PushGameObjectHandle(lua_State* state, Scene* scene, ObjectId id)
		{
			auto* handle = static_cast<LuaGameObjectHandle*>(lua_newuserdatauv(state, sizeof(LuaGameObjectHandle), 0));
			handle->scene = scene;
			handle->id = id;
			luaL_setmetatable(state, GameObjectMetatable);
		}

		void PushComponentHandle(
			lua_State* state, Scene* scene, ObjectId id, LuaComponentKind kind)
		{
			auto* handle = static_cast<LuaComponentHandle*>(
				lua_newuserdatauv(state, sizeof(LuaComponentHandle), 0));
			handle->scene = scene;
			handle->id = id;
			handle->kind = kind;
			luaL_setmetatable(state, ComponentMetatable);
		}

		void PushLuaString(lua_State* state, const std::string& value)
		{
			lua_pushlstring(state, value.data(), value.size());
		}

		int CheckInteger(lua_State* state, int argument)
		{
			const lua_Integer value = luaL_checkinteger(state, argument);
			if (value < std::numeric_limits<int>::min() ||
				value > std::numeric_limits<int>::max())
			{
				luaL_argerror(state, argument, "integer is outside the supported range");
				return 0;
			}
			return static_cast<int>(value);
		}

		int LuaGetName(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			const std::string& name = object->GetName();
			lua_pushlstring(state, name.data(), name.size());
			return 1;
		}

		int LuaGetPosition(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			const glm::vec3& position = object->GetTransform().position;
			lua_pushnumber(state, position.x);
			lua_pushnumber(state, position.y);
			lua_pushnumber(state, position.z);
			return 3;
		}

		int LuaSetPosition(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			object->GetTransform().position = glm::vec3(
				static_cast<float>(luaL_checknumber(state, 2)),
				static_cast<float>(luaL_checknumber(state, 3)),
				static_cast<float>(luaL_checknumber(state, 4)));
			object->GetScene()->MarkDirty();
			return 0;
		}

		int LuaGetRotation(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			const glm::vec3& rotation = object->GetTransform().rotation;
			lua_pushnumber(state, rotation.x);
			lua_pushnumber(state, rotation.y);
			lua_pushnumber(state, rotation.z);
			return 3;
		}

		int LuaSetRotation(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			object->GetTransform().rotation = glm::vec3(
				static_cast<float>(luaL_checknumber(state, 2)),
				static_cast<float>(luaL_checknumber(state, 3)),
				static_cast<float>(luaL_checknumber(state, 4)));
			object->GetScene()->MarkDirty();
			return 0;
		}

		int LuaGetScale(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			const glm::vec3& scale = object->GetTransform().scale;
			lua_pushnumber(state, scale.x);
			lua_pushnumber(state, scale.y);
			lua_pushnumber(state, scale.z);
			return 3;
		}

		int LuaSetScale(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			object->GetTransform().scale = glm::vec3(
				static_cast<float>(luaL_checknumber(state, 2)),
				static_cast<float>(luaL_checknumber(state, 3)),
				static_cast<float>(luaL_checknumber(state, 4)));
			object->GetScene()->MarkDirty();
			return 0;
		}

		int LuaSetActive(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			object->SetActive(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaIsActive(lua_State* state)
		{
			GameObject* object = ResolveGameObject(state, CheckGameObjectHandle(state));
			lua_pushboolean(state, object->IsActive());
			return 1;
		}

		int LuaFindObject(lua_State* state)
		{
			LuaGameObjectHandle* handle = CheckGameObjectHandle(state);
			ResolveGameObject(state, handle);
			size_t nameLength = 0;
			const char* name = luaL_checklstring(state, 2, &nameLength);
			GameObject* object = handle->scene->FindObjectByName(std::string(name, nameLength));
			if (!object)
			{
				lua_pushnil(state);
				return 1;
			}

			PushGameObjectHandle(state, handle->scene, object->GetId());
			return 1;
		}

		int LuaCloneSelf(lua_State* state)
		{
			LuaGameObjectHandle* handle = CheckGameObjectHandle(state);
			ResolveGameObject(state, handle);
			GameObject* clone = handle->scene->DuplicateObject(handle->id);
			if (!clone)
			{
				luaL_error(state, "Could not clone GameObject");
				return 0;
			}

			PushGameObjectHandle(state, handle->scene, clone->GetId());
			return 1;
		}

		int LuaGetComponent(lua_State* state)
		{
			LuaGameObjectHandle* handle = CheckGameObjectHandle(state);
			GameObject* object = ResolveGameObject(state, handle);
			size_t typeLength = 0;
			const char* typeName = luaL_checklstring(state, 2, &typeLength);
			LuaComponentKind kind;
			bool recognizedType = true;
			{
				const std::string type(typeName, typeLength);
				if (type == "Transform")
					kind = LuaComponentKind::Transform;
				else if (type == "Sprite")
					kind = LuaComponentKind::Sprite;
				else if (type == "Label")
					kind = LuaComponentKind::Label;
				else if (type == "AudioStream")
					kind = LuaComponentKind::AudioStream;
				else
					recognizedType = false;
			}
			if (!recognizedType)
			{
				luaL_argerror(state, 2, "unknown Component type");
				return 0;
			}

			if (!FindComponent(object, kind))
			{
				lua_pushnil(state);
				return 1;
			}

			PushComponentHandle(state, handle->scene, handle->id, kind);
			return 1;
		}

		int LuaSceneInstantiate(lua_State* state)
		{
			LuaGameObjectHandle* templateHandle = CheckGameObjectHandle(state);
			ResolveGameObject(state, templateHandle);
			GameObject* instance =
				templateHandle->scene->CloneObject(templateHandle->id);
			if (!instance)
			{
				luaL_error(state, "Could not instantiate GameObject template");
				return 0;
			}

			PushGameObjectHandle(state, templateHandle->scene, instance->GetId());
			return 1;
		}

		void RegisterSceneApi(lua_State* state)
		{
			lua_newtable(state);
			lua_pushcfunction(state, LuaSceneInstantiate);
			lua_setfield(state, -2, "instantiate");
			lua_setglobal(state, "Scene");
		}

		int LuaComponentIsEnabled(lua_State* state)
		{
			Component* component = ResolveComponent(state, CheckComponentHandle(state));
			lua_pushboolean(state, component->IsEnabled());
			return 1;
		}

		int LuaComponentSetEnabled(lua_State* state)
		{
			Component* component = ResolveComponent(state, CheckComponentHandle(state));
			component->SetEnabled(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaTransformGetPosition(lua_State* state)
		{
			Transform* transform = ResolveTypedComponent<Transform>(
				state, CheckComponentHandle(state), LuaComponentKind::Transform);
			lua_pushnumber(state, transform->position.x);
			lua_pushnumber(state, transform->position.y);
			lua_pushnumber(state, transform->position.z);
			return 3;
		}

		int LuaTransformSetPosition(lua_State* state)
		{
			LuaComponentHandle* handle = CheckComponentHandle(state);
			Transform* transform = ResolveTypedComponent<Transform>(
				state, handle, LuaComponentKind::Transform);
			transform->position = glm::vec3(
				static_cast<float>(luaL_checknumber(state, 2)),
				static_cast<float>(luaL_checknumber(state, 3)),
				static_cast<float>(luaL_checknumber(state, 4)));
			handle->scene->MarkDirty();
			return 0;
		}

		int LuaTransformGetRotation(lua_State* state)
		{
			Transform* transform = ResolveTypedComponent<Transform>(
				state, CheckComponentHandle(state), LuaComponentKind::Transform);
			lua_pushnumber(state, transform->rotation.x);
			lua_pushnumber(state, transform->rotation.y);
			lua_pushnumber(state, transform->rotation.z);
			return 3;
		}

		int LuaTransformSetRotation(lua_State* state)
		{
			LuaComponentHandle* handle = CheckComponentHandle(state);
			Transform* transform = ResolveTypedComponent<Transform>(
				state, handle, LuaComponentKind::Transform);
			transform->rotation = glm::vec3(
				static_cast<float>(luaL_checknumber(state, 2)),
				static_cast<float>(luaL_checknumber(state, 3)),
				static_cast<float>(luaL_checknumber(state, 4)));
			handle->scene->MarkDirty();
			return 0;
		}

		int LuaTransformGetScale(lua_State* state)
		{
			Transform* transform = ResolveTypedComponent<Transform>(
				state, CheckComponentHandle(state), LuaComponentKind::Transform);
			lua_pushnumber(state, transform->scale.x);
			lua_pushnumber(state, transform->scale.y);
			lua_pushnumber(state, transform->scale.z);
			return 3;
		}

		int LuaTransformSetScale(lua_State* state)
		{
			LuaComponentHandle* handle = CheckComponentHandle(state);
			Transform* transform = ResolveTypedComponent<Transform>(
				state, handle, LuaComponentKind::Transform);
			transform->scale = glm::vec3(
				static_cast<float>(luaL_checknumber(state, 2)),
				static_cast<float>(luaL_checknumber(state, 3)),
				static_cast<float>(luaL_checknumber(state, 4)));
			handle->scene->MarkDirty();
			return 0;
		}

		int LuaSpriteGetTexturePath(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			PushLuaString(state, sprite->GetTexturePath());
			return 1;
		}

		int LuaSpriteSetTexturePath(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			sprite->SetTexturePath(std::string(value, length));
			return 0;
		}

		int LuaSpriteGetPixelsPerUnit(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushnumber(state, sprite->GetPixelsPerUnit());
			return 1;
		}

		int LuaSpriteSetPixelsPerUnit(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetPixelsPerUnit(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaSpriteIsFlipX(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushboolean(state, sprite->IsFlippedHorizontally());
			return 1;
		}

		int LuaSpriteSetFlipX(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetFlippedHorizontally(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaSpriteIsFlipY(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushboolean(state, sprite->IsFlippedVertically());
			return 1;
		}

		int LuaSpriteSetFlipY(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetFlippedVertically(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaSpriteIsSpriteSheetEnabled(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushboolean(state, sprite->IsSpriteSheetEnabled());
			return 1;
		}

		int LuaSpriteSetSpriteSheetEnabled(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetSpriteSheetEnabled(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaSpriteGetSpriteSheetFrameCount(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetFrameCount());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFrameCount(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetSpriteSheetFrameCount(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetStartFrame(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetStartFrame());
			return 1;
		}

		int LuaSpriteSetSpriteSheetStartFrame(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetSpriteSheetStartFrame(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetFrameWidth(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetFrameWidth());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFrameWidth(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetSpriteSheetFrameWidth(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetFrameHeight(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetFrameHeight());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFrameHeight(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetSpriteSheetFrameHeight(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetFramesPerSecond(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			lua_pushnumber(state, sprite->GetSpriteSheetFramesPerSecond());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFramesPerSecond(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Sprite);
			sprite->SetSpriteSheetFramesPerSecond(
				static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaLabelGetText(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			PushLuaString(state, label->GetText());
			return 1;
		}

		int LuaLabelSetText(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			label->SetText(std::string(value, length));
			return 0;
		}

		int LuaLabelGetFontPath(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			PushLuaString(state, label->GetFontPath());
			return 1;
		}

		int LuaLabelSetFontPath(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			label->SetFontPath(std::string(value, length));
			return 0;
		}

		int LuaLabelGetFontSize(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			lua_pushinteger(state, label->GetFontSize());
			return 1;
		}

		int LuaLabelSetFontSize(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			label->SetFontSize(CheckInteger(state, 2));
			return 0;
		}

		int LuaLabelGetColor(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			const glm::vec4& color = label->GetColor();
			lua_pushnumber(state, color.r);
			lua_pushnumber(state, color.g);
			lua_pushnumber(state, color.b);
			lua_pushnumber(state, color.a);
			return 4;
		}

		int LuaLabelSetColor(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::Label);
			label->SetColor(glm::vec4(
				static_cast<float>(luaL_checknumber(state, 2)),
				static_cast<float>(luaL_checknumber(state, 3)),
				static_cast<float>(luaL_checknumber(state, 4)),
				static_cast<float>(luaL_checknumber(state, 5))));
			return 0;
		}

		int LuaAudioGetPath(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			PushLuaString(state, audio->GetAudioPath());
			return 1;
		}

		int LuaAudioSetPath(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			audio->SetAudioPath(std::string(value, length));
			return 0;
		}

		int LuaAudioGetPlaybackMode(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			lua_pushstring(state, audio->GetPlaybackMode() ==
				AudioPlaybackMode::SoundEffect ? "SoundEffect" : "Music");
			return 1;
		}

		int LuaAudioSetPlaybackMode(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			AudioPlaybackMode mode = AudioPlaybackMode::Music;
			bool recognizedMode = true;
			{
				const std::string modeName(value, length);
				if (modeName == "Music")
					mode = AudioPlaybackMode::Music;
				else if (modeName == "SoundEffect")
					mode = AudioPlaybackMode::SoundEffect;
				else
					recognizedMode = false;
			}
			if (!recognizedMode)
			{
				luaL_argerror(state, 2, "expected AudioPlayback.Music or AudioPlayback.SoundEffect");
				return 0;
			}
			audio->SetPlaybackMode(mode);
			return 0;
		}

		int LuaAudioIsAutoPlay(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			lua_pushboolean(state, audio->IsAutoPlay());
			return 1;
		}

		int LuaAudioSetAutoPlay(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			audio->SetAutoPlay(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaAudioIsLooping(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			lua_pushboolean(state, audio->IsLooping());
			return 1;
		}

		int LuaAudioSetLooping(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			audio->SetLooping(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaAudioGetVolume(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			lua_pushnumber(state, audio->GetVolume());
			return 1;
		}

		int LuaAudioSetVolume(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			audio->SetVolume(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaAudioIsPlaying(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			lua_pushboolean(state, audio->IsPlaying());
			return 1;
		}

		int LuaAudioPlay(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			lua_pushboolean(state, audio->Play());
			return 1;
		}

		int LuaAudioStop(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), LuaComponentKind::AudioStream);
			audio->Stop();
			return 0;
		}

		void RegisterComponentApi(lua_State* state)
		{
			if (luaL_newmetatable(state, ComponentMetatable))
			{
				lua_pushvalue(state, -1);
				lua_setfield(state, -2, "__index");
				const luaL_Reg methods[] = {
					{ "is_enabled", LuaComponentIsEnabled },
					{ "set_enabled", LuaComponentSetEnabled },
					{ "get_position", LuaTransformGetPosition },
					{ "set_position", LuaTransformSetPosition },
					{ "get_rotation", LuaTransformGetRotation },
					{ "set_rotation", LuaTransformSetRotation },
					{ "get_scale", LuaTransformGetScale },
					{ "set_scale", LuaTransformSetScale },
					{ "get_texture_path", LuaSpriteGetTexturePath },
					{ "set_texture_path", LuaSpriteSetTexturePath },
					{ "get_pixels_per_unit", LuaSpriteGetPixelsPerUnit },
					{ "set_pixels_per_unit", LuaSpriteSetPixelsPerUnit },
					{ "is_flip_x", LuaSpriteIsFlipX },
					{ "set_flip_x", LuaSpriteSetFlipX },
					{ "is_flip_y", LuaSpriteIsFlipY },
					{ "set_flip_y", LuaSpriteSetFlipY },
					{ "is_sprite_sheet_enabled", LuaSpriteIsSpriteSheetEnabled },
					{ "set_sprite_sheet_enabled", LuaSpriteSetSpriteSheetEnabled },
					{ "get_sprite_sheet_frame_count", LuaSpriteGetSpriteSheetFrameCount },
					{ "set_sprite_sheet_frame_count", LuaSpriteSetSpriteSheetFrameCount },
					{ "get_sprite_sheet_start_frame", LuaSpriteGetSpriteSheetStartFrame },
					{ "set_sprite_sheet_start_frame", LuaSpriteSetSpriteSheetStartFrame },
					{ "get_sprite_sheet_frame_width", LuaSpriteGetSpriteSheetFrameWidth },
					{ "set_sprite_sheet_frame_width", LuaSpriteSetSpriteSheetFrameWidth },
					{ "get_sprite_sheet_frame_height", LuaSpriteGetSpriteSheetFrameHeight },
					{ "set_sprite_sheet_frame_height", LuaSpriteSetSpriteSheetFrameHeight },
					{ "get_sprite_sheet_frames_per_second",
						LuaSpriteGetSpriteSheetFramesPerSecond },
					{ "set_sprite_sheet_frames_per_second",
						LuaSpriteSetSpriteSheetFramesPerSecond },
					{ "get_text", LuaLabelGetText },
					{ "set_text", LuaLabelSetText },
					{ "get_font_path", LuaLabelGetFontPath },
					{ "set_font_path", LuaLabelSetFontPath },
					{ "get_font_size", LuaLabelGetFontSize },
					{ "set_font_size", LuaLabelSetFontSize },
					{ "get_color", LuaLabelGetColor },
					{ "set_color", LuaLabelSetColor },
					{ "get_audio_path", LuaAudioGetPath },
					{ "set_audio_path", LuaAudioSetPath },
					{ "get_playback_mode", LuaAudioGetPlaybackMode },
					{ "set_playback_mode", LuaAudioSetPlaybackMode },
					{ "is_auto_play", LuaAudioIsAutoPlay },
					{ "set_auto_play", LuaAudioSetAutoPlay },
					{ "is_looping", LuaAudioIsLooping },
					{ "set_looping", LuaAudioSetLooping },
					{ "get_volume", LuaAudioGetVolume },
					{ "set_volume", LuaAudioSetVolume },
					{ "is_playing", LuaAudioIsPlaying },
					{ "play", LuaAudioPlay },
					{ "stop", LuaAudioStop },
					{ nullptr, nullptr }
				};
				luaL_setfuncs(state, methods, 0);
			}
			lua_pop(state, 1);

			lua_newtable(state);
			lua_pushliteral(state, "Transform");
			lua_setfield(state, -2, "Transform");
			lua_pushliteral(state, "Sprite");
			lua_setfield(state, -2, "Sprite");
			lua_pushliteral(state, "Label");
			lua_setfield(state, -2, "Label");
			lua_pushliteral(state, "AudioStream");
			lua_setfield(state, -2, "AudioStream");
			lua_setglobal(state, "Component");

			lua_newtable(state);
			lua_pushliteral(state, "Music");
			lua_setfield(state, -2, "Music");
			lua_pushliteral(state, "SoundEffect");
			lua_setfield(state, -2, "SoundEffect");
			lua_setglobal(state, "AudioPlayback");
		}

		bool QueryInputState(lua_State* state, bool (*query)(SDL_Scancode))
		{
			size_t keyNameLength = 0;
			const char* keyName = luaL_checklstring(state, 1, &keyNameLength);
			const SDL_Scancode scancode = Input::GetScancodeFromName(
				std::string(keyName, keyNameLength));
			if (scancode == SDL_SCANCODE_UNKNOWN)
			{
				luaL_argerror(state, 1, "unknown SDL scancode name");
				return false;
			}
			return query(scancode);
		}

		int LuaKeyDown(lua_State* state)
		{
			lua_pushboolean(state, QueryInputState(state, Input::IsKeyDown));
			return 1;
		}

		int LuaKeyPressed(lua_State* state)
		{
			lua_pushboolean(state, QueryInputState(state, Input::IsKeyPressed));
			return 1;
		}

		int LuaKeyReleased(lua_State* state)
		{
			lua_pushboolean(state, QueryInputState(state, Input::IsKeyReleased));
			return 1;
		}

		bool QueryMouseButtonState(lua_State* state, bool (*query)(Uint8))
		{
			size_t buttonNameLength = 0;
			const char* buttonName = luaL_checklstring(state, 1, &buttonNameLength);
			const Uint8 button = Input::GetMouseButtonFromName(
				std::string(buttonName, buttonNameLength));
			if (button == 0)
			{
				luaL_argerror(state, 1, "unknown mouse button name");
				return false;
			}
			return query(button);
		}

		int LuaMouseButtonDown(lua_State* state)
		{
			lua_pushboolean(state, QueryMouseButtonState(state, Input::IsMouseButtonDown));
			return 1;
		}

		int LuaMouseButtonPressed(lua_State* state)
		{
			lua_pushboolean(state, QueryMouseButtonState(state, Input::IsMouseButtonPressed));
			return 1;
		}

		int LuaMouseButtonReleased(lua_State* state)
		{
			lua_pushboolean(state, QueryMouseButtonState(state, Input::IsMouseButtonReleased));
			return 1;
		}

		int LuaMousePosition(lua_State* state)
		{
			int x = 0;
			int y = 0;
			Input::GetMousePosition(x, y);
			lua_pushinteger(state, x);
			lua_pushinteger(state, y);
			return 2;
		}

		void RegisterInputApi(lua_State* state)
		{
			lua_newtable(state);
			lua_pushcfunction(state, LuaKeyDown);
			lua_setfield(state, -2, "key_down");
			lua_pushcfunction(state, LuaKeyPressed);
			lua_setfield(state, -2, "key_pressed");
			lua_pushcfunction(state, LuaKeyReleased);
			lua_setfield(state, -2, "key_released");
			lua_pushcfunction(state, LuaMouseButtonDown);
			lua_setfield(state, -2, "mouse_button_down");
			lua_pushcfunction(state, LuaMouseButtonPressed);
			lua_setfield(state, -2, "mouse_button_pressed");
			lua_pushcfunction(state, LuaMouseButtonReleased);
			lua_setfield(state, -2, "mouse_button_released");
			lua_pushcfunction(state, LuaMousePosition);
			lua_setfield(state, -2, "mouse_position");
			lua_setglobal(state, "Input");
		}

		void RegisterGameObjectApi(lua_State* state)
		{
			if (luaL_newmetatable(state, GameObjectMetatable))
			{
				lua_pushvalue(state, -1);
				lua_setfield(state, -2, "__index");
				const luaL_Reg methods[] = {
					{ "get_name", LuaGetName },
					{ "get_position", LuaGetPosition },
					{ "set_position", LuaSetPosition },
					{ "get_rotation", LuaGetRotation },
					{ "set_rotation", LuaSetRotation },
					{ "get_scale", LuaGetScale },
					{ "set_scale", LuaSetScale },
					{ "is_active", LuaIsActive },
					{ "set_active", LuaSetActive },
					{ "find_object", LuaFindObject },
					{ "clone", LuaCloneSelf },
					{ "get_component", LuaGetComponent },
					{ nullptr, nullptr }
				};
				luaL_setfuncs(state, methods, 0);
			}
			lua_pop(state, 1);
		}
	}

	ScriptComponent::ScriptComponent(GameObject* gameObject)
		: Component(gameObject)
		, state(nullptr)
		, loadAttempted(false)
		, startCalled(false)
		, failed(false)
	{
	}

	ScriptComponent::~ScriptComponent()
	{
		CloseScript();
	}

	void ScriptComponent::SetScriptPath(const std::string& value)
	{
		if (scriptPath == value)
			return;

		CloseScript();
		scriptPath = value;
		loadAttempted = false;
		startCalled = false;
		failed = false;
		MarkDirty();
	}

	void ScriptComponent::Update(float deltaTime)
	{
		if (failed || scriptPath.empty())
			return;

		if (!loadAttempted)
		{
			loadAttempted = true;
			if (!LoadScript())
			{
				failed = true;
				return;
			}
		}

		if (!startCalled)
		{
			startCalled = true;
			if (!CallStart())
			{
				failed = true;
				return;
			}
		}

		if (!CallUpdate(deltaTime))
			failed = true;
	}

	bool ScriptComponent::LoadScript()
	{
		state = luaL_newstate();
		if (!state)
		{
			LOG_ERROR("Could not create Lua state for script: " + scriptPath);
			return false;
		}

		luaL_openlibs(state);
		RegisterComponentApi(state);
		RegisterSceneApi(state);
		RegisterGameObjectApi(state);
		RegisterInputApi(state);

		std::filesystem::path resolvedPath(scriptPath);
		if (resolvedPath.is_relative())
		{
			const GameObject* gameObject = GetGameObject();
			const Scene* scene = gameObject ? gameObject->GetScene() : nullptr;
			if (scene && !scene->GetAssetRoot().empty())
				resolvedPath = scene->GetAssetRoot() / resolvedPath;
		}

		if (luaL_loadfile(state, resolvedPath.string().c_str()) != LUA_OK ||
			lua_pcall(state, 0, 0, 0) != LUA_OK)
		{
			ReportLuaError("load");
			CloseScript();
			return false;
		}
		return true;
	}

	bool ScriptComponent::CallStart()
	{
		lua_getglobal(state, "on_start");
		if (!lua_isfunction(state, -1))
		{
			lua_pop(state, 1);
			return true;
		}

		const GameObject* gameObject = GetGameObject();
		PushGameObjectHandle(state, gameObject->GetScene(), gameObject->GetId());
		if (lua_pcall(state, 1, 0, 0) != LUA_OK)
		{
			ReportLuaError("on_start");
			return false;
		}
		return true;
	}

	bool ScriptComponent::CallUpdate(float deltaTime)
	{
		lua_getglobal(state, "on_update");
		if (!lua_isfunction(state, -1))
		{
			lua_pop(state, 1);
			return true;
		}

		const GameObject* gameObject = GetGameObject();
		PushGameObjectHandle(state, gameObject->GetScene(), gameObject->GetId());
		lua_pushnumber(state, deltaTime);
		if (lua_pcall(state, 2, 0, 0) != LUA_OK)
		{
			ReportLuaError("on_update");
			return false;
		}
		return true;
	}

	void ScriptComponent::ReportLuaError(const char* callback)
	{
		const char* message = lua_tostring(state, -1);
		LOG_ERROR("Lua script '" + scriptPath + "' " + callback + " error: " +
			(message ? message : "unknown error"));
		lua_pop(state, 1);
	}

	void ScriptComponent::CloseScript()
	{
		if (state)
		{
			lua_close(state);
			state = nullptr;
		}
	}
}
