#include "LuaBindings.h"

#include "KingdomEngine/Scene/Scene.h"

namespace KE
{
	namespace LuaBindings
	{
		namespace
		{
		int LuaSceneInstantiate(lua_State* state)
		{
			GameObjectHandle* templateHandle = CheckGameObjectHandle(state);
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

		}

		void RegisterSceneBindings(lua_State* state)
		{
			lua_newtable(state);
			lua_pushcfunction(state, LuaSceneInstantiate);
			lua_setfield(state, -2, "instantiate");
			lua_setglobal(state, "Scene");
		}

	}
}
