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
#include <vector>

namespace Editor
{
	class MarkdownPreviewRenderer : public imgui_md
	{
	protected:
		void BLOCK_H(const MD_BLOCK_H_DETAIL* details, bool enter) override
		{
			if (enter)
			{
				m_hlevel = details->level;
				ImGui::NewLine();
				ImGui::SetWindowFontScale(details->level == 1 ? 1.5f :
					(details->level == 2 ? 1.3f : 1.15f));
				ImGui::PushFont(get_font());
				ImGui::PushStyleColor(ImGuiCol_Text,
					ImGui::GetStyle().Colors[ImGuiCol_PlotHistogram]);
				return;
			}

			ImGui::PopStyleColor();
			ImGui::PopFont();
			m_hlevel = 0;
			ImGui::SetWindowFontScale(1.0f);
			if (details->level <= 2)
			{
				ImGui::NewLine();
				ImGui::Separator();
			}
		}

		void BLOCK_CODE(const MD_BLOCK_CODE_DETAIL*, bool enter) override
		{
			m_is_code = enter;
			if (enter)
			{
				ImGui::NewLine();
				ImGui::BeginGroup();
				ImGui::PushStyleColor(ImGuiCol_Text,
					ImGui::GetStyle().Colors[ImGuiCol_PlotHistogram]);
				return;
			}

			ImGui::PopStyleColor();
			ImGui::EndGroup();
			const ImVec2 minimum = ImGui::GetItemRectMin();
			const ImVec2 maximum = ImGui::GetItemRectMax();
			ImGui::GetWindowDrawList()->AddRect(
				ImVec2(minimum.x - 4.0f, minimum.y - 3.0f),
				ImVec2(maximum.x + 4.0f, maximum.y + 3.0f),
				ImGui::GetColorU32(ImGuiCol_Border), 3.0f);
			ImGui::NewLine();
		}

		void SPAN_STRONG(bool enter) override
		{
			m_is_strong = enter;
			if (enter)
			{
				ImGui::PushFont(get_font());
				return;
			}
			ImGui::PopFont();
		}

		void SPAN_CODE(bool enter) override
		{
			if (enter)
			{
				ImGui::PushStyleColor(ImGuiCol_Text,
					ImGui::GetStyle().Colors[ImGuiCol_PlotHistogram]);
				return;
			}
			ImGui::PopStyleColor();
		}

		ImFont* get_font() const override
		{
			if (m_hlevel > 0 || m_is_strong)
				return KE::ImGuiManager::Get().GetBoldFont();
			return nullptr;
		}
	};

	class MarkdownWindow : public KE::ImWindow
	{
	public:
		MarkdownWindow() : KE::ImWindow("Markdown", 0, 0, 0, 0, false, false, KE::DockSide::MAIN_RIGHT)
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
			showSource = false;
			return true;
		}

		void DockBeside(ImGuiID referenceDockID)
		{
			KE::ImGuiManager& imguiManager = KE::ImGuiManager::Get();
			const ImGuiID preferredDockID = imguiManager.GetDockSides().dock_main_right;
			if (preferredDockID != 0 && ImGui::DockBuilderGetNode(preferredDockID))
			{
				SetNextDockID(preferredDockID);
				return;
			}

			if (referenceDockID == 0 ||
				(properties.dockID != 0 && properties.dockID != referenceDockID))
				return;

			if (!ImGui::DockBuilderGetNode(referenceDockID))
			{
				LOG_ERROR("Could not dock Markdown beside Code Editor: dock node was not found");
				return;
			}

			ImGuiID markdownDockID = 0;
			ImGuiID editorDockID = 0;
			ImGui::DockBuilderSplitNode(referenceDockID, ImGuiDir_Right, 0.35f,
				&markdownDockID, &editorDockID);
			if (markdownDockID == 0 || editorDockID == 0)
			{
				LOG_ERROR("Could not split the Code Editor dock for the Markdown panel");
				return;
			}

			ImGui::DockBuilderFinish(imguiManager.GetDockspaceID());
			SetNextDockID(markdownDockID);
		}

		void OnRender() override
		{
			if (filePath.empty())
			{
				ImGui::TextDisabled("Open a .md file from the Content Browser");
				return;
			}

			if (ImGui::Button(showSource ? "Preview" : "Source"))
				showSource = !showSource;
			ImGui::SameLine();
			if (ImGui::Button("Copy Markdown"))
				ImGui::SetClipboardText(markdown.c_str());
			ImGui::SameLine();
			const std::string displayPath = filePath.string();
			ImGui::TextWrapped("%s", displayPath.c_str());
			ImGui::Separator();

			ImGui::BeginChild("MarkdownDocument", ImVec2(0.0f, 0.0f), false);
			if (showSource)
			{
				std::vector<char> source(markdown.begin(), markdown.end());
				source.push_back('\0');
				ImGui::InputTextMultiline("##MarkdownSource", source.data(), source.size(),
					ImVec2(0.0f, 0.0f), ImGuiInputTextFlags_ReadOnly);
			}
			else
			{
				const int renderResult = markdownRenderer.print(
					markdown.c_str(), markdown.c_str() + markdown.size());
				if (renderResult != 0)
					ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
						"Markdown rendering failed (error %d)", renderResult);
			}
			ImGui::EndChild();
		}

	private:
		std::filesystem::path filePath;
		std::string markdown;
		MarkdownPreviewRenderer markdownRenderer;
		bool showSource = false;
	};
}

#endif
