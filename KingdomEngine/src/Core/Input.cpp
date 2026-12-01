#include "KingdomEngine/Core/Input.h"

namespace KE
{
	std::array<bool, SDL_NUM_SCANCODES> Input::heldKeys = {};
	std::array<bool, SDL_NUM_SCANCODES> Input::pressedKeys = {};
	std::array<bool, SDL_NUM_SCANCODES> Input::releasedKeys = {};

	void Input::BeginFrame()
	{
		pressedKeys.fill(false);
		releasedKeys.fill(false);
	}

	void Input::ProcessEvent(const SDL_Event& event)
	{
		if (event.type == SDL_KEYDOWN)
		{
			const SDL_Scancode scancode = event.key.keysym.scancode;
			if (scancode <= SDL_SCANCODE_UNKNOWN || scancode >= SDL_NUM_SCANCODES)
				return;

			const std::size_t index = static_cast<std::size_t>(scancode);
			if (!heldKeys[index] && event.key.repeat == 0)
				pressedKeys[index] = true;
			heldKeys[index] = true;
		}
		else if (event.type == SDL_KEYUP)
		{
			const SDL_Scancode scancode = event.key.keysym.scancode;
			if (scancode <= SDL_SCANCODE_UNKNOWN || scancode >= SDL_NUM_SCANCODES)
				return;

			const std::size_t index = static_cast<std::size_t>(scancode);
			if (heldKeys[index])
				releasedKeys[index] = true;
			heldKeys[index] = false;
		}
		else if (event.type == SDL_WINDOWEVENT &&
			event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
		{
			Clear();
		}
	}

	SDL_Scancode Input::GetScancodeFromName(const std::string& keyName)
	{
		return SDL_GetScancodeFromName(keyName.c_str());
	}

	bool Input::IsKeyDown(SDL_Scancode scancode)
	{
		return scancode > SDL_SCANCODE_UNKNOWN && scancode < SDL_NUM_SCANCODES &&
			heldKeys[static_cast<std::size_t>(scancode)];
	}

	bool Input::IsKeyPressed(SDL_Scancode scancode)
	{
		return scancode > SDL_SCANCODE_UNKNOWN && scancode < SDL_NUM_SCANCODES &&
			pressedKeys[static_cast<std::size_t>(scancode)];
	}

	bool Input::IsKeyReleased(SDL_Scancode scancode)
	{
		return scancode > SDL_SCANCODE_UNKNOWN && scancode < SDL_NUM_SCANCODES &&
			releasedKeys[static_cast<std::size_t>(scancode)];
	}

	void Input::Clear()
	{
		heldKeys.fill(false);
		pressedKeys.fill(false);
		releasedKeys.fill(false);
	}
}
