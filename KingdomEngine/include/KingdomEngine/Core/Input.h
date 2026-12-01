#pragma once

#include <array>
#include <string>

#include <SDL/SDL.h>

namespace KE
{
	class Input
	{
	public:
		static void BeginFrame();
		static void ProcessEvent(const SDL_Event& event);
		static SDL_Scancode GetScancodeFromName(const std::string& keyName);
		static bool IsKeyDown(SDL_Scancode scancode);
		static bool IsKeyPressed(SDL_Scancode scancode);
		static bool IsKeyReleased(SDL_Scancode scancode);

	private:
		static std::array<bool, SDL_NUM_SCANCODES> heldKeys;
		static std::array<bool, SDL_NUM_SCANCODES> pressedKeys;
		static std::array<bool, SDL_NUM_SCANCODES> releasedKeys;

		static void Clear();
	};
}
