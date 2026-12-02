#pragma once

#include <string>
#include <vector>
#include <array>
#include <functional>
#include <memory>
#include <unordered_set>
#include <unordered_map>
#include <map>
#include <regex>
#include <utility>
#include "imgui.h"
#include "LuaSupport.h"

class TextEditor
{
public:
	enum class PaletteIndex
	{
		Default,
		Keyword,
		Number,
		String,
		CharLiteral,
		Punctuation,
		Preprocessor,
		Identifier,
		KnownIdentifier,
		PreprocIdentifier,
		Comment,
		MultiLineComment,
		Background,
		Cursor,
		Selection,
		ErrorMarker,
		Breakpoint,
		LineNumber,
		CurrentLineFill,
		CurrentLineFillInactive,
		CurrentLineEdge,
		ControlKeyword,
		Function,
		BuiltinFunction,
		Variable,
		Parameter,
		UnusedVariable,
		Property,
		Module,
		Constant,
		SelfVar,
		Operator,
		Escape,
		DocTag,
		DocType,
		Bracket1,
		Bracket2,
		Bracket3,
		Label,
		Attribute,
		WarningMarker,
		IndentGuide,
		IndentGuideActive,
		Max
	};

	enum class SelectionMode
	{
		Normal,
		Word,
		Line
	};

	struct Breakpoint
	{
		int mLine;
		bool mEnabled;
		std::string mCondition;

		Breakpoint()
			: mLine(-1)
			, mEnabled(false)
		{}
	};

	// Represents a character coordinate from the user's point of view,
	// i. e. consider an uniform grid (assuming fixed-width font) on the
	// screen as it is rendered, and each cell has its own coordinate, starting from 0.
	// Tabs are counted as [1..mTabSize] count empty spaces, depending on
	// how many space is necessary to reach the next tab stop.
	// For example, coordinate (1, 5) represents the character 'B' in a line "\tABC", when mTabSize = 4,
	// because it is rendered as "    ABC" on the screen.
	struct Coordinates
	{
		int mLine, mColumn;
		Coordinates() : mLine(0), mColumn(0) {}
		Coordinates(int aLine, int aColumn) : mLine(aLine), mColumn(aColumn)
		{
			assert(aLine >= 0);
			assert(aColumn >= 0);
		}
		static Coordinates Invalid()
		{
			Coordinates invalid;
			invalid.mLine = -1;
			invalid.mColumn = -1;
			return invalid;
		}

		bool operator ==(const Coordinates& o) const
		{
			return
				mLine == o.mLine &&
				mColumn == o.mColumn;
		}

		bool operator !=(const Coordinates& o) const
		{
			return
				mLine != o.mLine ||
				mColumn != o.mColumn;
		}

		bool operator <(const Coordinates& o) const
		{
			if (mLine != o.mLine)
				return mLine < o.mLine;
			return mColumn < o.mColumn;
		}

		bool operator >(const Coordinates& o) const
		{
			if (mLine != o.mLine)
				return mLine > o.mLine;
			return mColumn > o.mColumn;
		}

		bool operator <=(const Coordinates& o) const
		{
			if (mLine != o.mLine)
				return mLine < o.mLine;
			return mColumn <= o.mColumn;
		}

		bool operator >=(const Coordinates& o) const
		{
			if (mLine != o.mLine)
				return mLine > o.mLine;
			return mColumn >= o.mColumn;
		}
	};

	struct Identifier
	{
		Coordinates mLocation;
		std::string mDeclaration;
	};

	struct CompletionItem
	{
		std::string mText;
		std::string mDetail;
		std::string mDocumentation;
		int mKind = 0;
		std::string mInsertText;   // se vazio usa mText
		bool mSnippet = false;     // mInsertText e um snippet ($0, ${1:padrao})
	};

	typedef std::function<void(const std::string&, std::vector<CompletionItem>&)> CompletionProvider;

	typedef std::string String;
	typedef std::unordered_map<std::string, Identifier> Identifiers;
	typedef std::unordered_set<std::string> Keywords;
	typedef std::map<int, std::string> ErrorMarkers;
	typedef std::unordered_set<int> Breakpoints;
	typedef std::array<ImU32, (unsigned)PaletteIndex::Max> Palette;
	typedef uint8_t Char;

	struct Glyph
	{
		Char mChar;
		PaletteIndex mColorIndex = PaletteIndex::Default;
		bool mComment : 1;
		bool mMultiLineComment : 1;
		bool mPreprocessor : 1;

		Glyph(Char aChar, PaletteIndex aColorIndex) : mChar(aChar), mColorIndex(aColorIndex),
			mComment(false), mMultiLineComment(false), mPreprocessor(false) {}
	};

	typedef std::vector<Glyph> Line;
	typedef std::vector<Line> Lines;

	struct LanguageDefinition
	{
		typedef std::pair<std::string, PaletteIndex> TokenRegexString;
		typedef std::vector<TokenRegexString> TokenRegexStrings;
		typedef bool(*TokenizeCallback)(const char * in_begin, const char * in_end, const char *& out_begin, const char *& out_end, PaletteIndex & paletteIndex);

		std::string mName;
		Keywords mKeywords;
		Identifiers mIdentifiers;
		Identifiers mPreprocIdentifiers;
		std::string mCommentStart, mCommentEnd, mSingleLineComment;
		char mPreprocChar;
		bool mAutoIndentation;

		TokenizeCallback mTokenize;

		TokenRegexStrings mTokenRegexStrings;

		bool mCaseSensitive;
		bool mLuaServices = false; // habilita realce semantico/autocomplete/diagnosticos de Lua

		LanguageDefinition()
			: mPreprocChar('#'), mAutoIndentation(true), mTokenize(nullptr), mCaseSensitive(true)
		{
		}

		static const LanguageDefinition& CPlusPlus(const std::vector<const char*>& identifiers);
		static const LanguageDefinition& HLSL();
		static const LanguageDefinition& GLSL();
		static const LanguageDefinition& C();
		static const LanguageDefinition& SQL();
		static const LanguageDefinition& AngelScript();
		static const LanguageDefinition& Lua();
	};

	TextEditor();
	~TextEditor();

	void SetLanguageDefinition(const LanguageDefinition& aLanguageDef);
	const LanguageDefinition& GetLanguageDefinition() const { return mLanguageDefinition; }

	const Palette& GetPalette() const { return mPaletteBase; }
	void SetPalette(const Palette& aValue);

	void SetErrorMarkers(const ErrorMarkers& aMarkers) { mErrorMarkers = aMarkers; }
	void SetBreakpoints(const Breakpoints& aMarkers) { mBreakpoints = aMarkers; }

	void Render(const char* aTitle, const ImVec2& aSize = ImVec2(), bool aBorder = false);
	void SetText(const std::string& aText);
	std::string GetText() const;

	void SetTextLines(const std::vector<std::string>& aLines);
	std::vector<std::string> GetTextLines() const;

	std::string GetSelectedText() const;
	std::string GetCurrentLineText()const;

	int GetTotalLines() const { return (int)mLines.size(); }
	bool IsOverwrite() const { return mOverwrite; }

	void SetReadOnly(bool aValue);
	bool IsReadOnly() const { return mReadOnly; }
	bool IsTextChanged() const { return mTextChanged; }
	bool IsCursorPositionChanged() const { return mCursorPositionChanged; }

	bool IsColorizerEnabled() const { return mColorizerEnabled; }
	void SetColorizerEnable(bool aValue);

	Coordinates GetCursorPosition() const { return GetActualCursorCoordinates(); }
	void SetCursorPosition(const Coordinates& aPosition);

	inline void SetHandleMouseInputs    (bool aValue){ mHandleMouseInputs    = aValue;}
	inline bool IsHandleMouseInputsEnabled() const { return mHandleKeyboardInputs; }

	inline void SetHandleKeyboardInputs (bool aValue){ mHandleKeyboardInputs = aValue;}
	inline bool IsHandleKeyboardInputsEnabled() const { return mHandleKeyboardInputs; }

	inline void SetImGuiChildIgnored    (bool aValue){ mIgnoreImGuiChild     = aValue;}
	inline bool IsImGuiChildIgnored() const { return mIgnoreImGuiChild; }

	inline void SetShowWhitespaces(bool aValue) { mShowWhitespaces = aValue; }
	inline bool IsShowingWhitespaces() const { return mShowWhitespaces; }

	void SetTabSize(int aValue);
	inline int GetTabSize() const { return mTabSize; }

	void InsertText(const std::string& aValue);
	void InsertText(const char* aValue);

	void MoveUp(int aAmount = 1, bool aSelect = false);
	void MoveDown(int aAmount = 1, bool aSelect = false);
	void MoveLeft(int aAmount = 1, bool aSelect = false, bool aWordMode = false);
	void MoveRight(int aAmount = 1, bool aSelect = false, bool aWordMode = false);
	void MoveTop(bool aSelect = false);
	void MoveBottom(bool aSelect = false);
	void MoveHome(bool aSelect = false);
	void MoveEnd(bool aSelect = false);

	void SetSelectionStart(const Coordinates& aPosition);
	void SetSelectionEnd(const Coordinates& aPosition);
	void SetSelection(const Coordinates& aStart, const Coordinates& aEnd, SelectionMode aMode = SelectionMode::Normal);
	void SelectWordUnderCursor();
	void SelectAll();
	bool HasSelection() const;

	void Copy();
	void Cut();
	void Paste();
	void Delete();

	bool CanUndo() const;
	bool CanRedo() const;
	void Undo(int aSteps = 1);
	void Redo(int aSteps = 1);

	// ----- Search -----
	void OpenFind();
	void CloseFind();
	bool IsFindOpen() const { return mFindOpen; }
	bool IsReplaceOpen() const { return mReplaceOpen; }

	// ----- Go to line -----
	void OpenGoToLine();
	bool IsGoToLineOpen() const { return mGoToLineOpen; }

	// ----- Bracket matching -----
	void JumpToMatchingBracket();

	// ----- Line operations -----
	void DuplicateLine();
	void MoveLineUp();
	void MoveLineDown();
	void DeleteLine();
	void InsertLineAbove();
	void InsertLineBelow();
	void ToggleComment();

	// ----- Autocomplete -----
	void SetCompletionProvider(CompletionProvider aProvider) { mCompletionProvider = std::move(aProvider); }
	void TriggerAutocomplete();
	void CloseAutocomplete();
	bool IsAutocompleteOpen() const { return mAutocompleteOpen; }

	// ----- Lua (servicos de linguagem) -----
	void SetLuaServicesEnabled(bool aValue);
	bool IsLuaActive() const { return mLuaActive; }
	void SetLuaApi(const LuaSupport::ApiDatabase* aApi);
	const LuaSupport::Document* GetLuaDocument() const { return mLuaDoc.get(); }
	int GetErrorCount() const;
	int GetWarningCount() const;
	void FormatDocument();
	void GoToDefinition();
	bool GoToDefinitionAt(const Coordinates& aCoords);
	void OpenRename();
	void SetShowIndentGuides(bool aValue) { mShowIndentGuides = aValue; }
	bool IsShowingIndentGuides() const { return mShowIndentGuides; }
	void SetAutoEnd(bool aValue) { mAutoEnd = aValue; }
	bool IsAutoEnd() const { return mAutoEnd; }

	static const Palette& GetDarkPalette();
	static const Palette& GetLightPalette();
	static const Palette& GetRetroBluePalette();

private:
	typedef std::vector<std::pair<std::regex, PaletteIndex>> RegexList;

	struct EditorState
	{
		Coordinates mSelectionStart;
		Coordinates mSelectionEnd;
		Coordinates mCursorPosition;
	};

	class UndoRecord
	{
	public:
		UndoRecord() {}
		~UndoRecord() {}

		UndoRecord(
			const std::string& aAdded,
			const TextEditor::Coordinates aAddedStart,
			const TextEditor::Coordinates aAddedEnd,

			const std::string& aRemoved,
			const TextEditor::Coordinates aRemovedStart,
			const TextEditor::Coordinates aRemovedEnd,

			TextEditor::EditorState& aBefore,
			TextEditor::EditorState& aAfter);

		void Undo(TextEditor* aEditor);
		void Redo(TextEditor* aEditor);

		std::string mAdded;
		Coordinates mAddedStart;
		Coordinates mAddedEnd;

		std::string mRemoved;
		Coordinates mRemovedStart;
		Coordinates mRemovedEnd;

		EditorState mBefore;
		EditorState mAfter;
	};

	typedef std::vector<UndoRecord> UndoBuffer;

	void ProcessInputs();
	void Colorize(int aFromLine = 0, int aCount = -1);
	void ColorizeRange(int aFromLine = 0, int aToLine = 0);
	void ColorizeInternal();
	float TextDistanceToLineStart(const Coordinates& aFrom) const;
	void EnsureCursorVisible();
	int GetPageSize() const;
	std::string GetText(const Coordinates& aStart, const Coordinates& aEnd) const;
	Coordinates GetActualCursorCoordinates() const;
	Coordinates SanitizeCoordinates(const Coordinates& aValue) const;
	void Advance(Coordinates& aCoordinates) const;
	void DeleteRange(const Coordinates& aStart, const Coordinates& aEnd);
	int InsertTextAt(Coordinates& aWhere, const char* aValue);
	void AddUndo(UndoRecord& aValue, bool aMergeWithPrevious = false);
	Coordinates ScreenPosToCoordinates(const ImVec2& aPosition) const;
	Coordinates FindWordStart(const Coordinates& aFrom) const;
	Coordinates FindWordEnd(const Coordinates& aFrom) const;
	Coordinates FindNextWord(const Coordinates& aFrom) const;
	int GetCharacterIndex(const Coordinates& aCoordinates) const;
	int GetCharacterColumn(int aLine, int aIndex) const;
	int GetLineCharacterCount(int aLine) const;
	int GetLineMaxColumn(int aLine) const;
	bool IsOnWordBoundary(const Coordinates& aAt) const;
	void RemoveLine(int aStart, int aEnd);
	void RemoveLine(int aIndex);
	Line& InsertLine(int aIndex);
	void EnterCharacter(ImWchar aChar, bool aShift);
	void Backspace();
	void DeleteSelection();
	std::string GetWordUnderCursor() const;
	std::string GetWordAt(const Coordinates& aCoords) const;
	ImU32 GetGlyphColor(const Glyph& aGlyph) const;

	void HandleKeyboardInputs();
	void HandleMouseInputs();
	void Render();

	// ----- Autocomplete internals -----
	void RenderAutocomplete();
	void UpdateAutocomplete();
	void RenderOccurrences();
	std::string GetWordPrefixAtCursor() const;
	void ApplyCompletion(const CompletionItem& aItem);
	bool mAutocompleteOpen = false;
	int mAutocompleteSelected = 0;
	std::vector<CompletionItem> mAutocompleteItems;
	CompletionProvider mCompletionProvider;
	std::string mAutocompletePrefix;
	Coordinates mAutocompleteCursor;

	// ----- Search internals -----
	void RenderFindReplace();
	void RenderFindHighlights();
	void FindNext(bool aBackwards);
	void ReplaceOne();
	void ReplaceAll();
	void UpdateFindMatches();
	void SelectFindMatch(int aIndex);
	bool mFindOpen = false;
	bool mReplaceOpen = false;
	char mFindBuffer[256] = "";
	char mReplaceBuffer[256] = "";
	bool mFindCaseSensitive = false;
	bool mFindWholeWord = false;
	bool mFindRegex = false;
	std::vector<Coordinates> mFindMatchStarts;
	std::vector<Coordinates> mFindMatchEnds;
	int mFindCurrentMatch = -1;
	bool mFindFocusRequested = false;
	std::string mFindError;

	// ----- Go to line -----
	bool mGoToLineOpen = false;
	int mGoToLineValue = 1;
	bool mGoToLineFocusRequested = false;

	// ----- Bracket matching -----
	void RenderBracketHighlight();
	Coordinates GetMatchingBracket(const Coordinates& aFrom) const;
	static int BracketDepth(char c);

	// ----- Auto-close -----
	bool HandleAutoClose(ImWchar aChar);
	void GetSelectedLineRange(int& aStart, int& aEnd) const;

	// ----- Lua internals -----
	void EnsureLuaAnalysis();
	void RunLuaAnalysis();
	int OffsetFromCoordinates(const Coordinates& aCoords) const;
	Coordinates CoordinatesFromOffset(int aOffset) const;
	std::string LineIndentString(int aLine) const;
	std::string IndentUnit() const;
	void ApplyLineEdit(int aFirst, int aLast, const std::function<void()>& aMutator);
	void ReplaceLeadingWhitespace(int aLine, const std::string& aWhitespace);
	void ReplaceRangeAndSelect(const Coordinates& aStart, const Coordinates& aEnd, const std::string& aText, int aSelOffset, int aSelLength);
	void InsertSnippet(const Coordinates& aStart, const Coordinates& aEnd, const std::string& aBody);
	void UpdateLuaAutocomplete();
	void ApplyLuaCompletion(const CompletionItem& aItem);
	void EnterLuaNewline();
	void LuaAutoDedent();
	void ApplyRename(const std::string& aNewName);
	void RenderLuaRename();
	void RenderLuaLineDecorations(int aLine, const ImVec2& aLineStart, const ImVec2& aTextStart);
	void RenderLuaBlockHighlight();
	void RenderLuaSignatureHelp();
	void RenderLuaHover();
	bool mLuaServicesEnabled = true;
	bool mLuaActive = false;
	bool mLuaDirty = true;
	std::shared_ptr<LuaSupport::Document> mLuaDoc;
	const LuaSupport::ApiDatabase* mLuaApi = nullptr;
	bool mAutocompleteManual = false;
	Coordinates mAutocompleteReplaceStart;
	bool mShowIndentGuides = true;
	bool mAutoEnd = true;
	bool mRenameOpen = false;
	bool mRenameFocus = false;
	int mRenameOffset = 0;
	int mRenameCount = 0;
	char mRenameBuffer[128] = "";
	ImVec2 mHoverLastMouse = ImVec2(-1.0f, -1.0f);
	double mHoverSince = 0.0;

	float mLineSpacing;
	Lines mLines;
	EditorState mState;
	UndoBuffer mUndoBuffer;
	int mUndoIndex;

	int mTabSize;
	bool mOverwrite;
	bool mReadOnly;
	bool mWithinRender;
	bool mScrollToCursor;
	bool mScrollToTop;
	bool mTextChanged;
	bool mColorizerEnabled;
	float mTextStart;                   // position (in pixels) where a code line starts relative to the left of the TextEditor.
	int  mLeftMargin;
	bool mCursorPositionChanged;
	int mColorRangeMin, mColorRangeMax;
	SelectionMode mSelectionMode;
	bool mHandleKeyboardInputs;
	bool mHandleMouseInputs;
	bool mIgnoreImGuiChild;
	bool mShowWhitespaces;

	Palette mPaletteBase;
	Palette mPalette;
	LanguageDefinition mLanguageDefinition;
	RegexList mRegexList;

	bool mCheckComments;
	Breakpoints mBreakpoints;
	ErrorMarkers mErrorMarkers;
	ImVec2 mCharAdvance;
	Coordinates mInteractiveStart, mInteractiveEnd;
	std::string mLineBuffer;
	uint64_t mStartTime;

	float mLastClick;
};
