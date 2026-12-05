#ifndef CODE_EDITOR_WINDOW_H
#define CODE_EDITOR_WINDOW_H

#include <KingdomEngine/ImGui/ImWindow.h>
#include <KingdomEngine/Core/IO/File.h>
#include <ImGui/TextEditor.h>

#include "KingdomEditor/Project/ProjectManager.h"
#include "KingdomEditor/Utils/Globals.h"
#include "KingdomEditor/Utils/LuaEngineApi.h"

#include <filesystem>

namespace Editor
{
	class CodeEditorWindow : public KE::ImWindow
	{
	public:
		CodeEditorWindow() : KE::ImWindow("Code Editor", 640, 480, 1366, 98, true, false, KE::DockSide::MAIN)
		{
			properties.flags |= ImGuiWindowFlags_HorizontalScrollbar;
			fileIsLoaded = false;
			fileModified = false;
			cppFile = "";
			editor.SetShowWhitespaces(false);
		}

		void OnReady() override
		{
			// API Lua da engine (autocomplete, hover, signature help, diagnosticos).
			// A biblioteca padrao do Lua 5.5 ja vem registrada no ApiDatabase::Global().
			static bool luaApiRegistered = false;
			if (!luaApiRegistered)
			{
				luaApiRegistered = true;
				RegisterKingdomLuaApi(LuaSupport::ApiDatabase::Global());
				// Para desativar o aviso de "variavel global indefinida":
				// LuaSupport::ApiDatabase::Global().warnUndefinedGlobals = false;
			}
			editor.SetLuaApi(&LuaSupport::ApiDatabase::Global());

			std::vector<const char*> identifiers;
			auto lang = TextEditor::LanguageDefinition::CPlusPlus(identifiers);
			cppLanguageDefinition = lang;
			editor.SetLanguageDefinition(cppLanguageDefinition);
		}

		bool OpenFile(const std::string& filePath)
		{
			KE::File file;
			file.Open(filePath, KE::ModeFlags::READ);
			if (!file.IsOpen())
				return false;

			std::string contents = file.Read();
			file.Close();
			if (file.GetFile().bad())
			{
				LOG_ERROR("Could not read file: " + filePath);
				return false;
			}

			if (std::filesystem::path(filePath).extension() == ".lua")
				editor.SetLanguageDefinition(TextEditor::LanguageDefinition::Lua());
			else
				editor.SetLanguageDefinition(cppLanguageDefinition);

			editor.SetText(contents);
			cppFile = std::filesystem::path(filePath).string();
			fileIsLoaded = true;
			fileModified = false;
			return true;
		}

		bool HasUnsavedChanges() const
		{
			return fileIsLoaded && fileModified;
		}

		bool SaveFile()
		{
			if (!fileIsLoaded || cppFile.empty())
				return false;

			KE::File file;
			file.Open(cppFile, KE::ModeFlags::WRITE);
			if (!file.IsOpen())
				return false;

			file.Write(editor.GetText());
			file.GetFile().flush();
			const bool writeSucceeded = file.GetFile().good();
			file.Close();
			if (!writeSucceeded)
			{
				LOG_ERROR("Could not save file: " + cppFile);
				return false;
			}

			fileModified = false;
			LOG_INFO("Saved file: " + cppFile);
			return true;
		}

		void OnRender() override
		{
			//unload cpp file
			if (!ProjectManager::Get().GetLoadedProject() && fileIsLoaded)
			{
				fileIsLoaded = false;
				fileModified = false;
			}
			
			ImGuiIO& io = ImGui::GetIO();
			const bool saveRequested = Globals::CAN_SAVE_FILE ||
				(fileIsLoaded && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
					io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false));
			Globals::CAN_SAVE_FILE = false;
			
			if (KE::ImGuiManager::Get().GetTheme() == KE::DEFAULT)
				editor.SetPalette(TextEditor::GetDarkPalette());
			if (KE::ImGuiManager::Get().GetTheme() == KE::DARK)
				editor.SetPalette(TextEditor::GetDarkPalette());
			if (KE::ImGuiManager::Get().GetTheme() == KE::LIGHT)
				editor.SetPalette(TextEditor::GetLightPalette());
			
			auto cpos = editor.GetCursorPosition();
				const std::string fileName = std::filesystem::path(cppFile).filename().string();
			
			ImGui::Text("%6d/%-6d %6d lines  | %s | %s | %s | %s", cpos.mLine + 1, cpos.mColumn + 1, editor.GetTotalLines(),
			editor.IsOverwrite() ? "Ovr" : "Ins",
			fileModified ? "*" : " ",
				editor.GetLanguageDefinition().mName.c_str(), fileName.c_str());

			if (editor.IsLuaActive())
			{
				const int errors = editor.GetErrorCount();
				const int warnings = editor.GetWarningCount();
				ImGui::SameLine();
				if (errors > 0)
					ImGui::TextColored(ImVec4(0.96f, 0.28f, 0.28f, 1.0f), "| %d erro(s)", errors);
				else
					ImGui::TextColored(ImVec4(0.42f, 0.75f, 0.35f, 1.0f), "| sem erros");
				if (warnings > 0)
				{
					ImGui::SameLine();
					ImGui::TextColored(ImVec4(0.80f, 0.65f, 0.0f, 1.0f), "| %d aviso(s)", warnings);
				}
				ImGui::SameLine();
				ImGui::TextDisabled("| F12 definição | F2 renomear | Alt+Shift+F formatar | Ctrl+Espaço sugestões");
			}

			editor.Render("TextEditor");
			if (editor.IsTextChanged())
				fileModified = true;
			if (saveRequested)
				SaveFile();
		}
		
	private:
		TextEditor editor;
		bool fileIsLoaded;
		bool fileModified;
		std::string cppFile;
		TextEditor::LanguageDefinition cppLanguageDefinition;
		
	};
}

#endif
