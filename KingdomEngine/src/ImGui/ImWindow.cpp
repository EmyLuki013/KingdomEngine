#include "KingdomEngine/ImGui/ImWindow.h"
#include "KingdomEngine/ImGui/ImWindowManager.h"

namespace KE
{
	ImWindow::ImWindow(const std::string& name, float xPos, float yPos, float xSize, float ySize, bool visible, bool isFocus, DockSide dockSide)
		: focusRequested(false)
		, nextDockID(0)
	{
		properties.position = ImVec2(xPos, yPos);
		properties.size = ImVec2(xSize, ySize);
		properties.name = name;
		properties.dockSide = dockSide;
		properties.dockID = 0;
		properties.isVisible = visible;
		properties.isFocus = isFocus;
		properties.flags = 0;

		properties.isInitialized = false;

		REGISTER_IM_WINDOW(this);
	}

	ImWindow::~ImWindow()
	{
	}

	void ImWindow::Render()
	{
		///on the first render
		if (!properties.isInitialized)
		{
			ImGui::SetNextWindowPos(properties.position, ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowSize(properties.size, ImGuiCond_FirstUseEver);
			properties.isInitialized = true;
		}

		if (properties.isVisible)
		{
		    if (properties.isFocus || focusRequested)
            {
                ImGui::SetNextWindowFocus();
            }

			if (nextDockID != 0)
			{
				ImGui::SetNextWindowDockID(nextDockID, ImGuiCond_Always);
				nextDockID = 0;
			}

            ImGui::Begin(properties.name.c_str(), &properties.isVisible, properties.flags);
			properties.dockID = ImGui::GetWindowDockID();
			focusRequested = false;
            OnRender();
            ImGui::End();
		}
	}

	void ImWindow::Focus()
	{
		properties.isVisible = true;
		focusRequested = true;
	}
}
