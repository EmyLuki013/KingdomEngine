#ifndef PROJECTS_CONFIG_WINDOW_H
#define PROJECTS_CONFIG_WINDOW_H

#include <KingdomEngine/ImGui/ImWindow.h>
#include <KingdomEngine/Core/Log.h>

#include "KingdomEditor/Utils/GLVersionCombo.h"
#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/Utils/Globals.h"

#include <cstring>

namespace Editor
{
	class ProjectConfigWindow : public KE::ImWindow
	{
	public:
		ProjectConfigWindow() : KE::ImWindow("Project Configuration", 400, 100, 680, 480, false, false, KE::DockSide::NONE)
			, changed(false)
			, saveFailed(false)
		{
            properties.flags = ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
		}

		bool HasUnsavedChanges() const
		{
			return changed;
		}

		bool SaveChanges()
		{
			Project* project = ProjectManager::Get().GetLoadedProject();
			if (!project)
				return false;

			if (project->properties.name != projProp.name)
			{
				ProjectManager::Get().GetJson().GetData().RemoveMember(
					project->properties.name.c_str());
				project->properties.name = projProp.name;
				ProjectManager::Get().UpdateLoadedProjectJsonData();
			}

			project->properties.backgroundColor = projProp.backgroundColor;
			project->properties.glVersion = projProp.glVersion;
			project->properties.windowProperties.title = projProp.windowProperties.title;
			project->properties.windowProperties.width = projProp.windowProperties.width;
			project->properties.windowProperties.height = projProp.windowProperties.height;

			if (!project->SaveKepFile())
			{
				LOG_ERROR("Could not save pending project configuration changes");
				changed = true;
				saveFailed = true;
				return false;
			}

			changed = false;
			saveFailed = false;
			return true;
		}

		void OnReady() override
		{

		}

		void OnRender() override
		{
		    //get current project properties
		    if (ProjectManager::Get().GetLoadedProject() && Globals::PROJECT_CHANGED)
            {
                projProp.name = ProjectManager::Get().GetLoadedProject()->properties.name;
                projProp.glVersion = ProjectManager::Get().GetLoadedProject()->properties.glVersion;
                projProp.backgroundColor = ProjectManager::Get().GetLoadedProject()->properties.backgroundColor;
				projProp.windowProperties.title = ProjectManager::Get().GetLoadedProject()->properties.windowProperties.title;
				projProp.windowProperties.width = ProjectManager::Get().GetLoadedProject()->properties.windowProperties.width;
				projProp.windowProperties.height = ProjectManager::Get().GetLoadedProject()->properties.windowProperties.height;
				
                changed = false;
				saveFailed = false;
                Globals::PROJECT_CHANGED = false;
            }

            //render widgets
            strncpy(nameStr, projProp.name.c_str(), sizeof(nameStr) - 1);
            nameStr[sizeof(nameStr) - 1] = '\0';
			
			strncpy(windowTitleStr, projProp.windowProperties.title.c_str(), sizeof(windowTitleStr) - 1);
            windowTitleStr[sizeof(windowTitleStr) - 1] = '\0';

            if (ProjectManager::Get().GetLoadedProject())
            {
                //Project name
                ImGui::PushItemWidth(200);
                ImGui::InputText("Name", nameStr, IM_ARRAYSIZE(nameStr));
                ImGui::PopItemWidth();

                projProp.name.assign(nameStr);

                //GL Version
                GLVersionCombo(projProp.glVersion);

                //Background Color
                static bool showBGColor = false;
                if (ImGui::Button("Background Color"))
                {
                    showBGColor = !showBGColor;
                }

                static ImVec4 color = ImVec4(projProp.backgroundColor.r,
                                             projProp.backgroundColor.g,
                                             projProp.backgroundColor.b,
                                             projProp.backgroundColor.a);

                if (showBGColor)
                {
                    ImGui::SetNextWindowSize(ImVec2(350, 350));
                    ImGui::Begin("Color Picker", &showBGColor, ImGuiWindowFlags_NoResize);

                    if (ImGui::ColorPicker4("Background Color", (float*)&color))
                    {
                        projProp.backgroundColor.r = color.x;
                        projProp.backgroundColor.g = color.y;
                        projProp.backgroundColor.b = color.z;
                        projProp.backgroundColor.a = color.w;
                    }

                    ImGui::End();
                }
				
				//Window Properties
				ImGui::Separator();
				ImGui::Text("Window Propertie");
				
				ImGui::PushItemWidth(200);
				ImGui::InputText("Window Title", windowTitleStr, IM_ARRAYSIZE(windowTitleStr));
				ImGui::PopItemWidth();
				projProp.windowProperties.title.assign(windowTitleStr);
				
				ImGui::InputInt("Window Width", &projProp.windowProperties.width);
				ImGui::InputInt("Window Height", &projProp.windowProperties.height);
            }
            else
            {
                ImGui::Text("No project loaded");
            }

			if (Project* project = ProjectManager::Get().GetLoadedProject())
				changed = saveFailed || !PropertiesMatch(projProp, project->properties);
			else
				changed = false;

            ImGui::SetCursorPos(ImVec2(10, 450));
            if (ImGui::Button("Save Changes"))
				SaveChanges();
		}

    private:
		static bool PropertiesMatch(const ProjectProperties& a, const ProjectProperties& b)
		{
			return a.name == b.name &&
				a.glVersion == b.glVersion &&
				a.backgroundColor.r == b.backgroundColor.r &&
				a.backgroundColor.g == b.backgroundColor.g &&
				a.backgroundColor.b == b.backgroundColor.b &&
				a.backgroundColor.a == b.backgroundColor.a &&
				a.windowProperties.title == b.windowProperties.title &&
				a.windowProperties.width == b.windowProperties.width &&
				a.windowProperties.height == b.windowProperties.height;
		}

        char nameStr[128];
		char windowTitleStr[128];
        ProjectProperties projProp;
        bool changed;
		bool saveFailed;

	};
}

#endif
