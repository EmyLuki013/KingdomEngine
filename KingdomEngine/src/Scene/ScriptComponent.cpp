#include "KingdomEngine/Scene/ScriptComponent.h"

#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Scene/GameObject.h"
#include "KingdomEngine/Scene/Scene.h"
#include "../Scripting/LuaBindings.h"

#include <filesystem>

namespace KE
{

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
		LuaBindings::RegisterLuaBindings(state);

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
		LuaBindings::PushGameObjectHandle(state, gameObject->GetScene(), gameObject->GetId());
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
		LuaBindings::PushGameObjectHandle(state, gameObject->GetScene(), gameObject->GetId());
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
