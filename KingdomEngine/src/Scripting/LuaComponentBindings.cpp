#include "LuaBindings.h"

#include "KingdomEngine/Scene/AudioStreamComponent.h"
#include "KingdomEngine/Scene/Camera2DComponent.h"
#include "KingdomEngine/Scene/Camera3DComponent.h"
#include "KingdomEngine/Scene/Component.h"
#include "KingdomEngine/Scene/LabelComponent.h"
#include "KingdomEngine/Scene/MeshComponent.h"
#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Scene/SpriteComponent.h"
#include "KingdomEngine/Scene/Transform.h"

namespace KE
{
	namespace LuaBindings
	{
		namespace
		{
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
				state, CheckComponentHandle(state), ComponentKind::Transform);
			lua_pushnumber(state, transform->position.x);
			lua_pushnumber(state, transform->position.y);
			lua_pushnumber(state, transform->position.z);
			return 3;
		}

		int LuaTransformSetPosition(lua_State* state)
		{
			ComponentHandle* handle = CheckComponentHandle(state);
			Transform* transform = ResolveTypedComponent<Transform>(
				state, handle, ComponentKind::Transform);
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
				state, CheckComponentHandle(state), ComponentKind::Transform);
			lua_pushnumber(state, transform->rotation.x);
			lua_pushnumber(state, transform->rotation.y);
			lua_pushnumber(state, transform->rotation.z);
			return 3;
		}

		int LuaTransformSetRotation(lua_State* state)
		{
			ComponentHandle* handle = CheckComponentHandle(state);
			Transform* transform = ResolveTypedComponent<Transform>(
				state, handle, ComponentKind::Transform);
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
				state, CheckComponentHandle(state), ComponentKind::Transform);
			lua_pushnumber(state, transform->scale.x);
			lua_pushnumber(state, transform->scale.y);
			lua_pushnumber(state, transform->scale.z);
			return 3;
		}

		int LuaTransformSetScale(lua_State* state)
		{
			ComponentHandle* handle = CheckComponentHandle(state);
			Transform* transform = ResolveTypedComponent<Transform>(
				state, handle, ComponentKind::Transform);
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
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			PushLuaString(state, sprite->GetTexturePath());
			return 1;
		}

		int LuaSpriteSetTexturePath(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			sprite->SetTexturePath(std::string(value, length));
			return 0;
		}

		int LuaSpriteGetPixelsPerUnit(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushnumber(state, sprite->GetPixelsPerUnit());
			return 1;
		}

		int LuaSpriteSetPixelsPerUnit(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetPixelsPerUnit(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaSpriteIsFlipX(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushboolean(state, sprite->IsFlippedHorizontally());
			return 1;
		}

		int LuaSpriteSetFlipX(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetFlippedHorizontally(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaSpriteIsFlipY(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushboolean(state, sprite->IsFlippedVertically());
			return 1;
		}

		int LuaSpriteSetFlipY(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetFlippedVertically(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaSpriteIsSpriteSheetEnabled(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushboolean(state, sprite->IsSpriteSheetEnabled());
			return 1;
		}

		int LuaSpriteSetSpriteSheetEnabled(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetSpriteSheetEnabled(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaSpriteGetSpriteSheetFrameCount(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetFrameCount());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFrameCount(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetSpriteSheetFrameCount(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetStartFrame(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetStartFrame());
			return 1;
		}

		int LuaSpriteSetSpriteSheetStartFrame(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetSpriteSheetStartFrame(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetFrameWidth(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetFrameWidth());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFrameWidth(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetSpriteSheetFrameWidth(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetFrameHeight(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushinteger(state, sprite->GetSpriteSheetFrameHeight());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFrameHeight(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetSpriteSheetFrameHeight(CheckInteger(state, 2));
			return 0;
		}

		int LuaSpriteGetSpriteSheetFramesPerSecond(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			lua_pushnumber(state, sprite->GetSpriteSheetFramesPerSecond());
			return 1;
		}

		int LuaSpriteSetSpriteSheetFramesPerSecond(lua_State* state)
		{
			SpriteComponent* sprite = ResolveTypedComponent<SpriteComponent>(
				state, CheckComponentHandle(state), ComponentKind::Sprite);
			sprite->SetSpriteSheetFramesPerSecond(
				static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaLabelGetText(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), ComponentKind::Label);
			PushLuaString(state, label->GetText());
			return 1;
		}

		int LuaLabelSetText(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), ComponentKind::Label);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			label->SetText(std::string(value, length));
			return 0;
		}

		int LuaLabelGetFontPath(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), ComponentKind::Label);
			PushLuaString(state, label->GetFontPath());
			return 1;
		}

		int LuaLabelSetFontPath(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), ComponentKind::Label);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			label->SetFontPath(std::string(value, length));
			return 0;
		}

		int LuaLabelGetFontSize(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), ComponentKind::Label);
			lua_pushinteger(state, label->GetFontSize());
			return 1;
		}

		int LuaLabelSetFontSize(lua_State* state)
		{
			LabelComponent* label = ResolveTypedComponent<LabelComponent>(
				state, CheckComponentHandle(state), ComponentKind::Label);
			label->SetFontSize(CheckInteger(state, 2));
			return 0;
		}

		int LuaComponentGetColor(lua_State* state)
		{
			ComponentHandle* handle = CheckComponentHandle(state);
			Component* component = ResolveComponent(state, handle);
			if (handle->kind == ComponentKind::Label)
			{
				const glm::vec4& color =
					static_cast<LabelComponent*>(component)->GetColor();
				lua_pushnumber(state, color.r);
				lua_pushnumber(state, color.g);
				lua_pushnumber(state, color.b);
				lua_pushnumber(state, color.a);
				return 4;
			}
			if (handle->kind == ComponentKind::Mesh)
			{
				const glm::vec3& color =
					static_cast<MeshComponent*>(component)->GetColor();
				lua_pushnumber(state, color.r);
				lua_pushnumber(state, color.g);
				lua_pushnumber(state, color.b);
				return 3;
			}
			return luaL_error(state, "method is not available for this component type");
		}

		int LuaComponentSetColor(lua_State* state)
		{
			ComponentHandle* handle = CheckComponentHandle(state);
			Component* component = ResolveComponent(state, handle);
			if (handle->kind == ComponentKind::Label)
			{
				static_cast<LabelComponent*>(component)->SetColor(glm::vec4(
					static_cast<float>(luaL_checknumber(state, 2)),
					static_cast<float>(luaL_checknumber(state, 3)),
					static_cast<float>(luaL_checknumber(state, 4)),
					static_cast<float>(luaL_checknumber(state, 5))));
				return 0;
			}
			if (handle->kind == ComponentKind::Mesh)
			{
				static_cast<MeshComponent*>(component)->SetColor(glm::vec3(
					static_cast<float>(luaL_checknumber(state, 2)),
					static_cast<float>(luaL_checknumber(state, 3)),
					static_cast<float>(luaL_checknumber(state, 4))));
				return 0;
			}
			return luaL_error(state, "method is not available for this component type");
		}

		int LuaAudioGetPath(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			PushLuaString(state, audio->GetAudioPath());
			return 1;
		}

		int LuaAudioSetPath(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			audio->SetAudioPath(std::string(value, length));
			return 0;
		}

		int LuaAudioGetPlaybackMode(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			lua_pushstring(state, audio->GetPlaybackMode() ==
				AudioPlaybackMode::SoundEffect ? "SoundEffect" : "Music");
			return 1;
		}

		int LuaAudioSetPlaybackMode(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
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

		int LuaMeshGetType(lua_State* state)
		{
			MeshComponent* mesh = ResolveTypedComponent<MeshComponent>(
				state, CheckComponentHandle(state), ComponentKind::Mesh);
			const char* typeName = MeshTypeName(mesh->GetMeshType());
			if (!typeName)
				return luaL_error(state, "Mesh has an unsupported geometry type");
			lua_pushstring(state, typeName);
			return 1;
		}

		int LuaMeshSetType(lua_State* state)
		{
			MeshComponent* mesh = ResolveTypedComponent<MeshComponent>(
				state, CheckComponentHandle(state), ComponentKind::Mesh);
			size_t length = 0;
			const char* value = luaL_checklstring(state, 2, &length);
			const std::string typeName(value, length);
			for (int index = static_cast<int>(MeshType::Cube);
				index <= static_cast<int>(MeshType::Torus); ++index)
			{
				const MeshType type = static_cast<MeshType>(index);
				if (typeName == MeshTypeName(type))
				{
					mesh->SetMeshType(type);
					return 0;
				}
			}
			return luaL_argerror(state, 2,
				"expected MeshType.Cube, Sphere, Cylinder, Capsule, Plane, Cone, or Torus");
		}

		int LuaMeshGetOpacity(lua_State* state)
		{
			MeshComponent* mesh = ResolveTypedComponent<MeshComponent>(
				state, CheckComponentHandle(state), ComponentKind::Mesh);
			lua_pushnumber(state, mesh->GetOpacity());
			return 1;
		}

		int LuaMeshSetOpacity(lua_State* state)
		{
			MeshComponent* mesh = ResolveTypedComponent<MeshComponent>(
				state, CheckComponentHandle(state), ComponentKind::Mesh);
			mesh->SetOpacity(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaAudioIsAutoPlay(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			lua_pushboolean(state, audio->IsAutoPlay());
			return 1;
		}

		int LuaAudioSetAutoPlay(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			audio->SetAutoPlay(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaAudioIsLooping(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			lua_pushboolean(state, audio->IsLooping());
			return 1;
		}

		int LuaAudioSetLooping(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			audio->SetLooping(lua_toboolean(state, 2) != 0);
			return 0;
		}

		int LuaAudioGetVolume(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			lua_pushnumber(state, audio->GetVolume());
			return 1;
		}

		int LuaAudioSetVolume(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			audio->SetVolume(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaAudioIsPlaying(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			lua_pushboolean(state, audio->IsPlaying());
			return 1;
		}

		int LuaAudioPlay(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			lua_pushboolean(state, audio->Play());
			return 1;
		}

		int LuaAudioStop(lua_State* state)
		{
			AudioStreamComponent* audio = ResolveTypedComponent<AudioStreamComponent>(
				state, CheckComponentHandle(state), ComponentKind::AudioStream);
			audio->Stop();
			return 0;
		}

		int LuaCameraIsCurrent(lua_State* state)
		{
			ComponentHandle* handle = CheckComponentHandle(state);
			Component* component = ResolveComponent(state, handle);
			if (handle->kind == ComponentKind::Camera2D)
				lua_pushboolean(state,
					static_cast<Camera2DComponent*>(component)->IsCurrent());
			else if (handle->kind == ComponentKind::Camera3D)
				lua_pushboolean(state,
					static_cast<Camera3DComponent*>(component)->IsCurrent());
			else
				luaL_error(state, "method is not available for this component type");
			return 1;
		}

		int LuaCameraSetCurrent(lua_State* state)
		{
			ComponentHandle* handle = CheckComponentHandle(state);
			Component* component = ResolveComponent(state, handle);
			if (handle->kind == ComponentKind::Camera2D)
				static_cast<Camera2DComponent*>(component)->SetCurrent(
					lua_toboolean(state, 2) != 0);
			else if (handle->kind == ComponentKind::Camera3D)
				static_cast<Camera3DComponent*>(component)->SetCurrent(
					lua_toboolean(state, 2) != 0);
			else
				luaL_error(state, "method is not available for this component type");
			return 0;
		}

		int LuaCamera2DGetZoom(lua_State* state)
		{
			Camera2DComponent* camera = ResolveTypedComponent<Camera2DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera2D);
			lua_pushnumber(state, camera->GetZoom());
			return 1;
		}

		int LuaCamera2DSetZoom(lua_State* state)
		{
			Camera2DComponent* camera = ResolveTypedComponent<Camera2DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera2D);
			camera->SetZoom(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaCamera3DGetFieldOfView(lua_State* state)
		{
			Camera3DComponent* camera = ResolveTypedComponent<Camera3DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera3D);
			lua_pushnumber(state, camera->GetFieldOfView());
			return 1;
		}

		int LuaCamera3DSetFieldOfView(lua_State* state)
		{
			Camera3DComponent* camera = ResolveTypedComponent<Camera3DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera3D);
			camera->SetFieldOfView(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaCamera3DGetNearClipPlane(lua_State* state)
		{
			Camera3DComponent* camera = ResolveTypedComponent<Camera3DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera3D);
			lua_pushnumber(state, camera->GetNearClipPlane());
			return 1;
		}

		int LuaCamera3DSetNearClipPlane(lua_State* state)
		{
			Camera3DComponent* camera = ResolveTypedComponent<Camera3DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera3D);
			camera->SetNearClipPlane(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		int LuaCamera3DGetFarClipPlane(lua_State* state)
		{
			Camera3DComponent* camera = ResolveTypedComponent<Camera3DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera3D);
			lua_pushnumber(state, camera->GetFarClipPlane());
			return 1;
		}

		int LuaCamera3DSetFarClipPlane(lua_State* state)
		{
			Camera3DComponent* camera = ResolveTypedComponent<Camera3DComponent>(
				state, CheckComponentHandle(state), ComponentKind::Camera3D);
			camera->SetFarClipPlane(static_cast<float>(luaL_checknumber(state, 2)));
			return 0;
		}

		}

		void RegisterComponentBindings(lua_State* state)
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
					{ "get_color", LuaComponentGetColor },
					{ "set_color", LuaComponentSetColor },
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
					{ "is_current", LuaCameraIsCurrent },
					{ "set_current", LuaCameraSetCurrent },
					{ "get_zoom", LuaCamera2DGetZoom },
					{ "set_zoom", LuaCamera2DSetZoom },
					{ "get_field_of_view", LuaCamera3DGetFieldOfView },
					{ "set_field_of_view", LuaCamera3DSetFieldOfView },
					{ "get_near_clip_plane", LuaCamera3DGetNearClipPlane },
					{ "set_near_clip_plane", LuaCamera3DSetNearClipPlane },
					{ "get_far_clip_plane", LuaCamera3DGetFarClipPlane },
					{ "set_far_clip_plane", LuaCamera3DSetFarClipPlane },
					{ "get_mesh_type", LuaMeshGetType },
					{ "set_mesh_type", LuaMeshSetType },
					{ "get_opacity", LuaMeshGetOpacity },
					{ "set_opacity", LuaMeshSetOpacity },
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
			lua_pushliteral(state, "Camera2D");
			lua_setfield(state, -2, "Camera2D");
			lua_pushliteral(state, "Camera3D");
			lua_setfield(state, -2, "Camera3D");
			lua_pushliteral(state, "Mesh");
			lua_setfield(state, -2, "Mesh");
			lua_setglobal(state, "Component");

			lua_newtable(state);
			lua_pushliteral(state, "Cube");
			lua_setfield(state, -2, "Cube");
			lua_pushliteral(state, "Sphere");
			lua_setfield(state, -2, "Sphere");
			lua_pushliteral(state, "Cylinder");
			lua_setfield(state, -2, "Cylinder");
			lua_pushliteral(state, "Capsule");
			lua_setfield(state, -2, "Capsule");
			lua_pushliteral(state, "Plane");
			lua_setfield(state, -2, "Plane");
			lua_pushliteral(state, "Cone");
			lua_setfield(state, -2, "Cone");
			lua_pushliteral(state, "Torus");
			lua_setfield(state, -2, "Torus");
			lua_setglobal(state, "MeshType");

			lua_newtable(state);
			lua_pushliteral(state, "Music");
			lua_setfield(state, -2, "Music");
			lua_pushliteral(state, "SoundEffect");
			lua_setfield(state, -2, "SoundEffect");
			lua_setglobal(state, "AudioPlayback");
		}

	}
}
