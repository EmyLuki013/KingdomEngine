#include "LuaBindings.h"

#include "KingdomEngine/Scene/Scene.h"
#include "KingdomEngine/Scene/Transform.h"

namespace KE
{
	namespace LuaBindings
	{
		namespace
		{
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
			GameObjectHandle* handle = CheckGameObjectHandle(state);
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
			GameObjectHandle* handle = CheckGameObjectHandle(state);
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
			GameObjectHandle* handle = CheckGameObjectHandle(state);
			GameObject* object = ResolveGameObject(state, handle);
			size_t typeLength = 0;
			const char* typeName = luaL_checklstring(state, 2, &typeLength);
			ComponentKind kind;
			bool recognizedType = true;
			{
				const std::string type(typeName, typeLength);
				if (type == "Transform")
					kind = ComponentKind::Transform;
				else if (type == "Sprite")
					kind = ComponentKind::Sprite;
				else if (type == "Label")
					kind = ComponentKind::Label;
				else if (type == "AudioStream")
					kind = ComponentKind::AudioStream;
				else if (type == "Camera2D")
					kind = ComponentKind::Camera2D;
				else if (type == "Camera3D")
					kind = ComponentKind::Camera3D;
				else if (type == "Mesh")
					kind = ComponentKind::Mesh;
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


		}

		void RegisterGameObjectBindings(lua_State* state)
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
}
