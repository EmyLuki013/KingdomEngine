#include <KingdomEngine/Core/Log.h>
#include <KingdomEngine/ImGui/ImMenu.h>
#include <KingdomEngine/ImGui/ImWindowManager.h>
#include <SDL/SDL.h>

#include "KingdomEditor/ImWindows/CodeEditorWindow.h"
#include "KingdomEditor/ImWindows/MarkdownWindow.h"

#include <filesystem>
#include <string>

namespace Editor
{
	class HelpMenu : public KE::ImMenu
	{
	public:
		HelpMenu() : KE::ImMenu("Help", true)
		{
		}

		void OnRender() override
		{
			if (ImGui::MenuItem("Engine Overview"))
				OpenDocumentation("engine.md");
			if (ImGui::MenuItem("Components"))
				OpenDocumentation("components.md");
			if (ImGui::MenuItem("C++ Classes"))
				OpenDocumentation("classes.md");
			if (ImGui::MenuItem("Lua API"))
				OpenDocumentation("lua-api.md");
		}

	private:
		static void OpenDocumentation(const char* filename)
		{
			char* executableBasePath = SDL_GetBasePath();
			if (!executableBasePath)
			{
				LOG_ERROR("Could not get executable path for documentation: " +
					std::string(SDL_GetError()));
				return;
			}

			const std::filesystem::path executableDirectory =
				std::filesystem::u8path(executableBasePath);
			SDL_free(executableBasePath);
			const std::filesystem::path documentPath =
				(executableDirectory / ".." / "doc" / filename).lexically_normal();

			std::error_code filesystemError;
			if (!std::filesystem::is_regular_file(documentPath, filesystemError))
			{
				if (filesystemError)
					LOG_ERROR("Could not check documentation file '" + documentPath.string() +
						"': " + filesystemError.message());
				else
					LOG_ERROR("Could not find documentation file: " + documentPath.string());
				return;
			}

			auto* markdownWindow = dynamic_cast<MarkdownWindow*>(
				KE::ImWindowManager::Get().GetWindow("Markdown"));
			if (!markdownWindow)
			{
				LOG_ERROR("Markdown window was not found");
				return;
			}

			if (markdownWindow->OpenFile(documentPath))
			{
				auto* codeEditorWindow = dynamic_cast<CodeEditorWindow*>(
					KE::ImWindowManager::Get().GetWindow("Code Editor"));
				if (codeEditorWindow)
					markdownWindow->DockBeside(codeEditorWindow->properties.dockID);
				KE::ImWindowManager::Get().FocusWindow("Markdown");
			}
		}
	};

	HelpMenu helpMenu;
}
