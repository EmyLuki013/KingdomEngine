#include "LuaBindings.h"

#include "KingdomEngine/Core/Input.h"

namespace KE
{
	namespace LuaBindings
	{
		namespace
		{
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

		}

		void RegisterInputBindings(lua_State* state)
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

	}
}
