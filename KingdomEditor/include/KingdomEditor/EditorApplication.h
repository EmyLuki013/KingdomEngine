#ifndef EDITOR_APPLICATION_H
#define EDITOR_APPLICATION_H

#include <KingdomEngine/Core/Application.h>
#include <KingdomEngine/Core/EntryPoint.h>
#include <KingdomEngine/Core/FontManager.h>
#include <KingdomEngine/ImGui/ImMenuManager.h>
#include <KingdomEngine/Renderer/OpenGL/Sprite.h>

#include <cstdint>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace Editor
{
	class EditorApplication : public KE::Application
	{
	public:
		EditorApplication();
		~EditorApplication();

		void OnReady() override;
		void OnUpdate() override;
		void OnEvent(KE::EventType evType) override;
		void OnImGuiRender() override;
		void OnMenuBarRender() override;
		void OnDockspaceUpdate() override;

	private:
		void RenderExecutionToolbar();
		void UpdateRuntimeEditorMode();

		bool closeAfterSave;
		std::filesystem::path sceneProjectPath;
		float saveFeedbackTimer;
		bool saveFeedbackSucceeded;
		KE::Sprite playIcon;
		KE::Sprite stopIcon;
		std::uint64_t toolbarIconContextGeneration = 0;
		bool runtimeEditorModeActive = false;
		std::vector<std::pair<std::string, bool>> runtimePanelVisibilitySnapshot;

	};
}

#endif
