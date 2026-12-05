#include "KingdomEditor/EditorApplication.h"
#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/DialogBox/SaveProjectDialogBox.h"
#include "KingdomEditor/DialogBox/ExcludeProjectDialogBox.h"
#include "KingdomEditor/DialogBox/BuildErrorDialogBox.h"
#include "KingdomEditor/Utils/Globals.h"
#include "KingdomEditor/Utils/SceneEditorContext.h"
#include "KingdomEditor/Utils/SceneFileUtils.h"
#include "KingdomEditor/Project/ProjectBuild.h"
#include <KingdomEngine/ImGui/ImWindowManager.h>

namespace Editor
{
    bool SaveProjectDialog::showing = false;
    bool ExcludeProjectDialog::showing = false;
    bool BuildErrorDialog::showing = false;
    std::string ExcludeProjectDialog::projectNameToRemove = "";

    EditorApplication::EditorApplication() : KE::Application(false)
    {
        closeAfterSave = false;
        saveFeedbackTimer = 0.0f;
        saveFeedbackSucceeded = false;

        ActivateImGui();

        //search fonts and load default font
        KE::FontManager::Get().FindFonts(KE::Core::FONTS_DIR, ".ttf");

        for (const auto &font : KE::FontManager::Get().GetFonts())
        {
            if (font->properties.filePath == KE::Core::FONTS_DIR + "\\Roboto-Regular.ttf")
            {
                font->properties.name = "Default";
                if (KE::ImGuiManager::Get().IsEnabled())
                    KE::ImGuiManager::Get().LoadFont(font);
            }
            else if (font->properties.filePath == KE::Core::FONTS_DIR + "\\Roboto-Bold.ttf")
            {
                font->properties.name = "Default Bold";
                if (KE::ImGuiManager::Get().IsEnabled())
                    KE::ImGuiManager::Get().LoadBoldFont(font);
            }
        }
    }

    EditorApplication::~EditorApplication()
    {

    }

    void EditorApplication::OnReady()
    {
        //check KE dir
        KE::Directory keDir;
        if (!keDir.DirExists(KE::Core::KE_DIRECTORY))
        {
            keDir.Create(KE::Core::KE_DIRECTORY);
            LOG_INFO("KE directory created");
        }

        //check projects dir
        KE::Directory projectsDir;
        if (!projectsDir.DirExists(Globals::KE_PROJECTS_DIRECTORY))
        {
            projectsDir.Create(Globals::KE_PROJECTS_DIRECTORY);
            LOG_INFO("Projects directory created");
        }

        LOG_WARN(keDir.GetCurrentDir());

        //open and load projects data file
        ProjectManager::Get().OpenProjectsFile();

        if (KE::ImGuiManager::Get().IsEnabled())
            ONREADY_ALL_IM_WINDOW();
    }

    void EditorApplication::OnUpdate()
    {
        auto* project = ProjectManager::Get().GetLoadedProject();
        if (project)
        {
            std::string newTitle = "Kingdom Engine - " + project->properties.name;
            GetWindow().SetTitle(newTitle);
            KE::Renderer::GetClearColor() = project->properties.backgroundColor;

            const std::filesystem::path newProjectPath = project->properties.path;
            if (sceneProjectPath != newProjectPath)
            {
                if (IsRuntimeSceneRunning())
                    StopRuntimeScene();

                auto& sceneManager = GetSceneManager();
                if (!sceneProjectPath.empty())
                {
                    const KE::Scene* currentScene = sceneManager.GetActiveScene();
                    if (currentScene && currentScene->IsDirty() && !sceneManager.GetActiveScenePath().empty())
                    {
                        std::string saveError;
                        if (!sceneManager.SaveActiveScene(saveError))
                            LOG_ERROR("Could not save the previous scene: " + saveError);
                    }
                }

                sceneProjectPath = newProjectPath;
                selectedSceneObjectId = 0;
                sceneManager.SetAssetRoot(sceneProjectPath);
                const std::filesystem::path sceneDirectory = sceneProjectPath / "scenes";
                std::error_code error;
                std::filesystem::create_directories(sceneDirectory, error);
                if (error)
                {
                    LOG_ERROR("Could not create project scene directory: " + error.message());
                    sceneManager.CreateScene("Main");
                }
                else
                {
                    const std::filesystem::path mainScenePath = sceneDirectory / "Main.scene";
                    std::filesystem::path defaultScenePath = project->properties.startupScene.empty()
                        ? mainScenePath
                        : std::filesystem::path(project->properties.startupScene);
                    if (!defaultScenePath.is_absolute())
                        defaultScenePath = sceneProjectPath / defaultScenePath;

                    std::error_code startupSceneError;
                    if (!std::filesystem::exists(defaultScenePath, startupSceneError) && !startupSceneError)
                    {
                        if (defaultScenePath.lexically_normal() != mainScenePath.lexically_normal())
                        {
                            LOG_WARN("Configured startup scene was not found; opening Main.scene instead");
                            project->properties.startupScene =
                                SceneFileUtils::ProjectRelativePath(mainScenePath, sceneProjectPath);
                            project->SaveKepFile();
                        }
                        defaultScenePath = mainScenePath;
                    }
                    else if (startupSceneError)
                    {
                        LOG_ERROR("Could not check the startup scene path: " + startupSceneError.message());
                        defaultScenePath = mainScenePath;
                    }

                    const bool sceneExists = std::filesystem::exists(defaultScenePath, error);
                    if (error)
                    {
                        LOG_ERROR("Could not check the default scene path: " + error.message());
                        sceneManager.CreateScene("Main");
                    }
                    else if (sceneExists)
                    {
                        std::string loadError;
                        if (!sceneManager.LoadScene(defaultScenePath, loadError))
                        {
                            LOG_ERROR("Could not load the project's default scene: " + loadError);
                            sceneManager.CreateScene("Main");
                        }
                    }
                    else
                    {
                        const std::filesystem::path legacyScenePath = sceneDirectory / "Main.scene.json";
                        const bool legacySceneExists = std::filesystem::exists(legacyScenePath, error);
                        if (error)
                        {
                            LOG_ERROR("Could not check the legacy default scene path: " + error.message());
                            sceneManager.CreateScene("Main");
                        }
                        else if (legacySceneExists)
                        {
                            std::filesystem::path scenePath = legacyScenePath;
                            std::string migrationError;
                            if (!SceneFileUtils::MigrateLegacySceneFile(legacyScenePath, scenePath, migrationError))
                                LOG_WARN("Could not migrate the legacy default scene: " + migrationError);

                            std::string loadError;
                            if (!sceneManager.LoadScene(scenePath, loadError))
                            {
                                LOG_ERROR("Could not load the project's default scene: " + loadError);
                                sceneManager.CreateScene("Main");
                            }
                        }
                        else
                        {
                            sceneManager.CreateScene("Main");
                            std::string saveError;
                            if (!sceneManager.SaveScene(defaultScenePath, saveError))
                                LOG_ERROR("Could not create the project's default scene: " + saveError);
                        }
                    }
                }
            }
        }
        else
        {
            KE::Renderer::GetClearColor() = KE::Color(0.20f, 0.20f, 0.20f);
            if (!sceneProjectPath.empty())
            {
                if (IsRuntimeSceneRunning())
                    StopRuntimeScene();

                const KE::Scene* currentScene = GetSceneManager().GetActiveScene();
                if (currentScene && currentScene->IsDirty() && !GetSceneManager().GetActiveScenePath().empty())
                {
                    std::string saveError;
                    if (!GetSceneManager().SaveActiveScene(saveError))
                        LOG_ERROR("Could not save the unloaded project scene: " + saveError);
                }
                GetSceneManager().CreateScene("Untitled");
                GetSceneManager().SetAssetRoot({});
                sceneProjectPath.clear();
                selectedSceneObjectId = 0;
            }
        }

        if (!ProjectManager::Get().GetLoadedProject())
        {
            GetWindow().SetTitle("Kingdom Engine - No Project Loaded");
        }

        static float progress = 0.0f;
        if (ProjectBuild::buildStarted && progress <= 0.90f)
        {
            ProjectBuild::buildProgress = progress;
            progress += 0.001f;
        }

        if (ProjectBuild::compileDone)
        {
            LOG_WARN("Project build finished");

            ProjectBuild::buildDone = true;
            ProjectBuild::buildStarted = false;
            ProjectBuild::compileDone = false;
            ProjectBuild::buildProgress = 0.0f;
            progress = 0.0f;

            SET_IM_WINDOW_VISIBLE("BuildProgressBar", false);
        }

        UpdateRuntimeEditorMode();
    }

    void EditorApplication::UpdateRuntimeEditorMode()
    {
        KE::ImWindowManager& windowManager = KE::ImWindowManager::Get();
        const bool runtimeIsActive = IsRuntimeSceneRunning();
        if (runtimeIsActive)
        {
            ImGuiWindow* viewportWindow = ImGui::FindWindowByName("Viewport");
            ImGuiWindow* gameImGuiWindow = ImGui::FindWindowByName("Game");
            KE::ImWindow* gameWindow = windowManager.GetWindow("Game");
            if (viewportWindow && gameWindow &&
                (!gameImGuiWindow || gameImGuiWindow->DockId != viewportWindow->DockId) &&
                viewportWindow->DockId != 0)
            {
                gameWindow->SetNextDockID(viewportWindow->DockId);
            }

            const bool enteringRuntime = !runtimeEditorModeActive;
            if (enteringRuntime)
            {
                runtimePanelVisibilitySnapshot.clear();
                for (KE::ImWindow* window : windowManager.GetWindows())
                {
                    runtimePanelVisibilitySnapshot.emplace_back(
                        window->properties.name, window->properties.isVisible);
                }
                runtimeEditorModeActive = true;
            }

            for (KE::ImWindow* window : windowManager.GetWindows())
                windowManager.SetWindowVisible(window->properties.name, window->properties.name == "Game");

            if (enteringRuntime)
                windowManager.FocusWindow("Game");

            const Project* project = ProjectManager::Get().GetLoadedProject();
            if (project)
            {
                const int width = project->properties.windowProperties.width;
                const int height = project->properties.windowProperties.height;
                if (width > 0 && height > 0)
                    KE::Renderer::GetFramebuffer().Resize(width, height);
            }
            return;
        }

        if (!runtimeEditorModeActive)
            return;

        for (const auto& windowVisibility : runtimePanelVisibilitySnapshot)
            windowManager.SetWindowVisible(windowVisibility.first, windowVisibility.second);
        runtimePanelVisibilitySnapshot.clear();
        runtimeEditorModeActive = false;

        SDL_Window* window = GetWindow().Get();
        if (window)
        {
            int drawableWidth = 0;
            int drawableHeight = 0;
            SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
            if (drawableWidth > 0 && drawableHeight > 0)
                KE::Renderer::GetFramebuffer().Resize(drawableWidth, drawableHeight);
        }
    }

    void EditorApplication::OnEvent(KE::EventType evType)
    {
        if (evType == KE::EventType::WindowClose)
        {
            if (ProjectManager::Get().GetLoadedProject())
            {
				if (SaveProjectDialog::HasUnsavedChanges())
				{
					SaveProjectDialog::SetShow();
					closeAfterSave = true;
				}
				else
				{
					Quit();
				}
            }
            else
            {
                Quit();
            }
        }
    }

    void EditorApplication::OnImGuiRender()
    {
        UPDATE_ALL_IM_WINDOW();

        ImGuiIO& io = ImGui::GetIO();
        Project* project = ProjectManager::Get().GetLoadedProject();
        if (!io.WantTextInput && !io.KeyCtrl && !io.KeyAlt &&
            ImGui::IsKeyPressed(ImGuiKey_F5, false))
        {
            ProjectManager& projectManager = ProjectManager::Get();
            KE::Application* application = KE::Application::GetInstance();
            if (io.KeyShift)
            {
                if (application && application->IsRuntimeSceneRunning())
                    projectManager.StopProject();
            }
            else if (!application || !application->IsRuntimeSceneRunning())
            {
                projectManager.RunProject();
            }
        }

        if (project && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false))
        {
            std::string sceneError;
            const bool sceneSaved = SceneFileUtils::SaveActiveScene(
                GetSceneManager(), project->properties.path, sceneError);
            if (!sceneSaved)
                LOG_ERROR("Could not save active scene with the project: " + sceneError);

            const bool projectSaved = project->SaveKepFile();
            saveFeedbackSucceeded = sceneSaved && projectSaved;
            saveFeedbackTimer = 1.6f;
        }

        //process save project dialog box
        KE::DialogResult saveProjectResult = SaveProjectDialog::Show();
        if (saveProjectResult == KE::DialogResult::Save)
        {
            if (closeAfterSave)
                Quit();
        }
        else if (saveProjectResult == KE::DialogResult::DontSave)
        {
            if (closeAfterSave)
                Quit();
        }
		else if (saveProjectResult == KE::DialogResult::Cancel)
		{
			closeAfterSave = false;
		}

        ExcludeProjectDialog::Show();
        BuildErrorDialog::Show();

        if (saveFeedbackTimer > 0.0f)
        {
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(
                ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - 12.0f,
                    viewport->WorkPos.y + viewport->WorkSize.y - 12.0f),
                ImGuiCond_Always, ImVec2(1.0f, 1.0f));
            ImGui::SetNextWindowBgAlpha(0.9f);
            ImGui::Begin("##ProjectSaveFeedback", nullptr,
                ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs);
            if (saveFeedbackSucceeded)
                ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.55f, 1.0f), "Project and scene saved");
            else
                ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "Save failed - see console");
            ImGui::End();

            saveFeedbackTimer -= io.DeltaTime;
            if (saveFeedbackTimer < 0.0f)
                saveFeedbackTimer = 0.0f;
        }
    }

    void EditorApplication::OnMenuBarRender()
    {
        UPDATE_ALL_IM_MENU();
        RenderExecutionToolbar();
    }

    void EditorApplication::RenderExecutionToolbar()
    {
        const std::uint64_t contextGeneration = KE::Renderer::GetContextGeneration();
        if (contextGeneration != toolbarIconContextGeneration)
        {
            toolbarIconContextGeneration = contextGeneration;
            playIcon.LoadTexture(KE::Core::ICONS_DIR + "\\PlayIcon.png");
            stopIcon.LoadTexture(KE::Core::ICONS_DIR + "\\StopIcon.png");
        }

        if (playIcon.GetTextureID() == 0 || stopIcon.GetTextureID() == 0)
            return;

        ImGui::BeginChild("##ExecutionToolbar", ImVec2(0.0f, 38.0f), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ProjectManager& projectManager = ProjectManager::Get();
        KE::Application* application = KE::Application::GetInstance();
        const bool isRunning = application && application->IsRuntimeSceneRunning();
        const bool canRun = projectManager.GetLoadedProject() != nullptr && !isRunning;
        const ImTextureID playTexture = (ImTextureID)(uintptr_t)playIcon.GetTextureID();
        const ImTextureID stopTexture = (ImTextureID)(uintptr_t)stopIcon.GetTextureID();

        ImGui::BeginDisabled(!canRun);
        if (ImGui::ImageButton("##RunProject", playTexture, ImVec2(24.0f, 24.0f)))
            projectManager.RunProject();
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Run (F5)");

        ImGui::SameLine();
        ImGui::BeginDisabled(!isRunning);
        if (ImGui::ImageButton("##StopProject", stopTexture, ImVec2(24.0f, 24.0f)))
            projectManager.StopProject();
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Stop (Shift+F5)");

        ImGui::EndChild();
    }

    void EditorApplication::OnDockspaceUpdate()
    {
        UPDATE_ALL_IM_WINDOW_DOCKSPACE(KE::ImGuiManager::Get());
    }
}

KE::Application *KE::CreateApplication()
{
    return new Editor::EditorApplication();
}
