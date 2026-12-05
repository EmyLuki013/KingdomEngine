#ifndef SAVE_PROJECT_DIALOG_BOX_H
#define SAVE_PROJECT_DIALOG_BOX_H

#include <KingdomEngine/ImGui/ImDialogBox.h>
#include <KingdomEngine/ImGui/ImWindowManager.h>
#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/Core/Log.h>

#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/ImWindows/CodeEditorWindow.h"
#include "KingdomEditor/ImWindows/ProjectConfigWindow.h"
#include "KingdomEditor/Utils/SceneFileUtils.h"

namespace Editor
{
    class SaveProjectDialog
    {
    public:
        static KE::DialogResult Show()
        {
            if (showing)
            {
                KE::DialogResult dialogResult = KE::DialogResult::None;

                ImGui::OpenPopup("Save Changes?");
                KE::DialogResult result = KE::ImDialogBox::ShowSaveDialog("Do you want to save changes to this project?");
                if (result != KE::DialogResult::None)
                {
                    dialogResult = result;
                }

                switch (dialogResult)
                {
                case KE::DialogResult::Save:
                {
                    Project* project = ProjectManager::Get().GetLoadedProject();
                    KE::Application* application = KE::Application::GetInstance();
                    if (!project || !application)
                    {
                        LOG_ERROR("Could not save changes: the project or application is unavailable");
                        showing = false;
                        return KE::DialogResult::Cancel;
                    }

                    KE::ImWindowManager& windowManager = KE::ImWindowManager::Get();
                    auto* codeEditor = dynamic_cast<CodeEditorWindow*>(
                        windowManager.GetWindow("Code Editor"));
                    if (codeEditor && codeEditor->HasUnsavedChanges() &&
                        !codeEditor->SaveFile())
                    {
                        LOG_ERROR("Could not save the modified code file");
                        showing = false;
                        return KE::DialogResult::Cancel;
                    }

                    auto* projectConfig = dynamic_cast<ProjectConfigWindow*>(
                        windowManager.GetWindow("Project Configuration"));
                    if (projectConfig && projectConfig->HasUnsavedChanges() &&
                        !projectConfig->SaveChanges())
                    {
                        showing = false;
                        return KE::DialogResult::Cancel;
                    }

                    KE::Scene* scene = application->GetSceneManager().GetActiveScene();
                    if (scene && scene->IsDirty())
                    {
                        std::string error;
                        if (!SceneFileUtils::SaveActiveScene(application->GetSceneManager(),
                            project->properties.path, error))
                        {
                            LOG_ERROR("Could not save active scene with the project: " + error);
                            showing = false;
                            return KE::DialogResult::Cancel;
                        }
                    }

                    if (!project->SaveKepFile())
                    {
                        LOG_ERROR("Could not save project file: " + project->properties.kepFile);
                        showing = false;
                        return KE::DialogResult::Cancel;
                    }
                    ProjectManager::Get().UnloadProject();
                    showing = false;
                    SET_IM_WINDOW_VISIBLE("Projects", true);
                    break;
                }
                case KE::DialogResult::DontSave:
                    CloseWithoutSaving();
                    showing = false;
                    break;
                case KE::DialogResult::Cancel:
                    showing = false;
                    break;
                default:
                    break;
                }

                return dialogResult;
            }

            return KE::DialogResult::None;
        }

        static void SetShow()
        {
            showing = true;
        }

        static bool HasUnsavedChanges()
        {
            KE::Application* application = KE::Application::GetInstance();
            const KE::Scene* scene = application
                ? application->GetSceneManager().GetActiveScene() : nullptr;
            KE::ImWindowManager& windowManager = KE::ImWindowManager::Get();
            auto* codeEditor = dynamic_cast<CodeEditorWindow*>(
                windowManager.GetWindow("Code Editor"));
            auto* projectConfig = dynamic_cast<ProjectConfigWindow*>(
                windowManager.GetWindow("Project Configuration"));
            return (scene && scene->IsDirty()) ||
                (codeEditor && codeEditor->HasUnsavedChanges()) ||
                (projectConfig && projectConfig->HasUnsavedChanges());
        }

        static void CloseWithoutSaving()
        {
            if (KE::Application* application = KE::Application::GetInstance())
                application->GetSceneManager().CreateScene("Untitled");
            ProjectManager::Get().UnloadProject();
            SET_IM_WINDOW_VISIBLE("Projects", true);
        }

        static bool IsShowing() { return showing; }

    private:
        static bool showing;

    };
}

#endif
