#include "KingdomEngine/Core/Input.h"

namespace KE
{
	std::array<bool, SDL_NUM_SCANCODES> Input::heldKeys = {};
	std::array<bool, SDL_NUM_SCANCODES> Input::pressedKeys = {};
	std::array<bool, SDL_NUM_SCANCODES> Input::releasedKeys = {};
	std::array<bool, SDL_BUTTON_X2 + 1> Input::heldMouseButtons = {};
	std::array<bool, SDL_BUTTON_X2 + 1> Input::pressedMouseButtons = {};
	std::array<bool, SDL_BUTTON_X2 + 1> Input::releasedMouseButtons = {};
	int Input::mouseX = 0;
	int Input::mouseY = 0;

	void Input::BeginFrame()
	{
		pressedKeys.fill(false);
		releasedKeys.fill(false);
		pressedMouseButtons.fill(false);
		releasedMouseButtons.fill(false);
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
		else if (event.type == SDL_MOUSEMOTION)
		{
			mouseX = event.motion.x;
			mouseY = event.motion.y;
		}
		else if (event.type == SDL_MOUSEBUTTONDOWN)
		{
			const Uint8 button = event.button.button;
			if (button == 0 || button > SDL_BUTTON_X2)
				return;

			mouseX = event.button.x;
			mouseY = event.button.y;
			if (!heldMouseButtons[button])
				pressedMouseButtons[button] = true;
			heldMouseButtons[button] = true;
		}
		else if (event.type == SDL_MOUSEBUTTONUP)
		{
			const Uint8 button = event.button.button;
			if (button == 0 || button > SDL_BUTTON_X2)
				return;

			mouseX = event.button.x;
			mouseY = event.button.y;
			if (heldMouseButtons[button])
				releasedMouseButtons[button] = true;
			heldMouseButtons[button] = false;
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

	void Input::UpdateMousePosition()
	{
		SDL_GetMouseState(&mouseX, &mouseY);
	}

	void Input::GetMousePosition(int& x, int& y)
	{
		x = mouseX;
		y = mouseY;
	}

	Uint8 Input::GetMouseButtonFromName(const std::string& buttonName)
	{
		if (buttonName == "left")
			return SDL_BUTTON_LEFT;
		if (buttonName == "middle")
			return SDL_BUTTON_MIDDLE;
		if (buttonName == "right")
			return SDL_BUTTON_RIGHT;
		if (buttonName == "x1")
			return SDL_BUTTON_X1;
		if (buttonName == "x2")
			return SDL_BUTTON_X2;
		return 0;
	}

	bool Input::IsMouseButtonDown(Uint8 button)
	{
		return button > 0 && button <= SDL_BUTTON_X2 && heldMouseButtons[button];
	}

	bool Input::IsMouseButtonPressed(Uint8 button)
	{
		return button > 0 && button <= SDL_BUTTON_X2 && pressedMouseButtons[button];
	}

	bool Input::IsMouseButtonReleased(Uint8 button)
	{
		return button > 0 && button <= SDL_BUTTON_X2 && releasedMouseButtons[button];
	}

	void Input::Clear()
	{
		heldKeys.fill(false);
		pressedKeys.fill(false);
		releasedKeys.fill(false);
		heldMouseButtons.fill(false);
		pressedMouseButtons.fill(false);
		releasedMouseButtons.fill(false);
	}
}
