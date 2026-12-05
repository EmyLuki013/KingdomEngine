#pragma once

#include "KingdomEngine/Scene/GameObject.h"

#include <lua.hpp>

namespace KE
{
	class Component;
	class Scene;

	namespace LuaBindings
	{
		enum class ComponentKind
		{
			Transform,
			Sprite,
			Label,
			AudioStream,
			Camera2D,
			Camera3D,
			Mesh
		};

		struct GameObjectHandle
		{
			Scene* scene;
			ObjectId id;
		};

		struct ComponentHandle
		{
			Scene* scene;
			ObjectId id;
			ComponentKind kind;
		};

		extern const char* const GameObjectMetatable;
		extern const char* const ComponentMetatable;

		GameObjectHandle* CheckGameObjectHandle(lua_State* state);
		ComponentHandle* CheckComponentHandle(lua_State* state);
		GameObject* ResolveGameObject(lua_State* state, GameObjectHandle* handle);
		GameObject* ResolveGameObject(lua_State* state, Scene* scene, ObjectId id);
		Component* FindComponent(GameObject* object, ComponentKind kind);
		Component* ResolveComponent(lua_State* state, ComponentHandle* handle);

		template<typename T>
		T* ResolveTypedComponent(
			lua_State* state, ComponentHandle* handle, ComponentKind expectedKind)
		{
			if (handle->kind != expectedKind)
			{
				luaL_error(state, "method is not available for this component type");
				return nullptr;
			}
			return static_cast<T*>(ResolveComponent(state, handle));
		}

		void PushGameObjectHandle(lua_State* state, Scene* scene, ObjectId id);
		void PushComponentHandle(
			lua_State* state, Scene* scene, ObjectId id, ComponentKind kind);
		void PushLuaString(lua_State* state, const std::string& value);
		int CheckInteger(lua_State* state, int argument);

		void RegisterLuaBindings(lua_State* state);
		void RegisterComponentBindings(lua_State* state);
		void RegisterFastNoiseLiteBindings(lua_State* state);
		void RegisterGameObjectBindings(lua_State* state);
		void RegisterInputBindings(lua_State* state);
		void RegisterSceneBindings(lua_State* state);
	}
}
