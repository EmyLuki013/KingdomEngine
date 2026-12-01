#ifndef MARKDOWN_WINDOW_H
#define MARKDOWN_WINDOW_H

#include <KingdomEngine/Core/Log.h>
#include <KingdomEngine/ImGui/ImWindow.h>
#include <ImGui/imgui_md.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>

namespace Editor
{
	class MarkdownWindow : public KE::ImWindow
	{
	public:
		MarkdownWindow() : KE::ImWindow("Markdown", 0, 0, 0, 0, false, false, KE::DockSide::MAIN)
		{
		}

		void OnReady() override
		{
		}

		bool OpenFile(const std::filesystem::path& path)
		{
			std::ifstream file(path, std::ios::binary);
			if (!file.is_open())
			{
				LOG_ERROR("Could not open Markdown file: " + path.string());
				return false;
			}

			std::string contents((std::istreambuf_iterator<char>(file)),
				std::istreambuf_iterator<char>());
			if (file.bad())
			{
				LOG_ERROR("Could not read Markdown file: " + path.string());
				return false;
			}

			filePath = path;
			markdown = std::move(contents);
			return true;
		}

		void OnRender() override
		{
			if (filePath.empty())
			{
				ImGui::TextDisabled("Open a .md file from the Content Browser");
				return;
			}

			const std::string displayPath = filePath.string();
			ImGui::TextWrapped("%s", displayPath.c_str());
			ImGui::Separator();

			ImGui::BeginChild("MarkdownDocument", ImVec2(0.0f, 0.0f), false);
			const int renderResult = markdownRenderer.print(
				markdown.c_str(), markdown.c_str() + markdown.size());
			if (renderResult != 0)
				ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
					"Markdown rendering failed (error %d)", renderResult);
			ImGui::EndChild();
		}

	private:
		std::filesystem::path filePath;
		std::string markdown;
		imgui_md markdownRenderer;
	};
}

#endif
