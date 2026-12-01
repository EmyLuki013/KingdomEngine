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
		static void UpdateMousePosition();
		static void GetMousePosition(int& x, int& y);
		static Uint8 GetMouseButtonFromName(const std::string& buttonName);
		static bool IsMouseButtonDown(Uint8 button);
		static bool IsMouseButtonPressed(Uint8 button);
		static bool IsMouseButtonReleased(Uint8 button);

	private:
		static std::array<bool, SDL_NUM_SCANCODES> heldKeys;
		static std::array<bool, SDL_NUM_SCANCODES> pressedKeys;
		static std::array<bool, SDL_NUM_SCANCODES> releasedKeys;
		static std::array<bool, SDL_BUTTON_X2 + 1> heldMouseButtons;
		static std::array<bool, SDL_BUTTON_X2 + 1> pressedMouseButtons;
		static std::array<bool, SDL_BUTTON_X2 + 1> releasedMouseButtons;
		static int mouseX;
		static int mouseY;

		static void Clear();
	};
}
