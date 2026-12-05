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

#include <limits>

namespace KE
{
	namespace LuaBindings
	{
		const char* const GameObjectMetatable = "KingdomEngine.GameObject";
		const char* const ComponentMetatable = "KingdomEngine.Component";

		GameObjectHandle* CheckGameObjectHandle(lua_State* state)
		{
			return static_cast<GameObjectHandle*>(luaL_checkudata(state, 1, GameObjectMetatable));
		}

		ComponentHandle* CheckComponentHandle(lua_State* state)
		{
			return static_cast<ComponentHandle*>(luaL_checkudata(state, 1, ComponentMetatable));
		}

		GameObject* ResolveGameObject(lua_State* state, GameObjectHandle* handle)
		{
			return ResolveGameObject(state, handle->scene, handle->id);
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

		Component* FindComponent(GameObject* object, ComponentKind kind)
		{
			switch (kind)
			{
			case ComponentKind::Transform: return object->GetComponent<Transform>();
			case ComponentKind::Sprite: return object->GetComponent<SpriteComponent>();
			case ComponentKind::Label: return object->GetComponent<LabelComponent>();
			case ComponentKind::AudioStream: return object->GetComponent<AudioStreamComponent>();
			case ComponentKind::Camera2D: return object->GetComponent<Camera2DComponent>();
			case ComponentKind::Camera3D: return object->GetComponent<Camera3DComponent>();
			case ComponentKind::Mesh: return object->GetComponent<MeshComponent>();
			}
			return nullptr;
		}

		Component* ResolveComponent(lua_State* state, ComponentHandle* handle)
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

		void PushGameObjectHandle(lua_State* state, Scene* scene, ObjectId id)
		{
			auto* handle = static_cast<GameObjectHandle*>(lua_newuserdatauv(state, sizeof(GameObjectHandle), 0));
			handle->scene = scene;
			handle->id = id;
			luaL_setmetatable(state, GameObjectMetatable);
		}

		void PushComponentHandle(lua_State* state, Scene* scene, ObjectId id, ComponentKind kind)
		{
			auto* handle = static_cast<ComponentHandle*>(lua_newuserdatauv(state, sizeof(ComponentHandle), 0));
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
			if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
			{
				luaL_argerror(state, argument, "integer is outside the supported range");
				return 0;
			}
			return static_cast<int>(value);
		}

		void RegisterLuaBindings(lua_State* state)
		{
			RegisterFastNoiseLiteBindings(state);
			RegisterComponentBindings(state);
			RegisterSceneBindings(state);
			RegisterGameObjectBindings(state);
			RegisterInputBindings(state);
		}
	}
}
