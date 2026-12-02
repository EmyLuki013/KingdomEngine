// ============================================================================
//  LuaSupport.h
//  Servicos de linguagem para Lua (Lua 5.5) usados pelo TextEditor:
//    - lexer + analisador tolerante a erros (escopos, tipos, referencias)
//    - realce semantico (estilo VS Code Dark+/Light+ com a extensao Lua)
//    - autocomplete contextual, signature help, hover, ir-para-definicao
//    - diagnosticos (sintaxe, globais indefinidas, membros inexistentes...)
//    - informacoes de blocos para indentacao e insercao automatica de 'end'
//
//  Este modulo NAO depende de ImGui nem da biblioteca Lua: e C++17 puro.
//  A API da engine (Scene, Input, GameObject...) e registrada de fora, em um
//  ApiDatabase (veja KingdomEditor/Utils/LuaEngineApi.h).
// ============================================================================
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace LuaSupport
{
	// ------------------------------------------------------------------------
	//  Estilos de realce (um por byte do texto)
	// ------------------------------------------------------------------------
	enum class Style : uint8_t
	{
		Default = 0,
		Comment,
		DocComment,
		DocTag,
		DocType,
		String,
		Escape,
		Number,
		Keyword,         // local, function, global, nil, true, false, and, or, not
		ControlKeyword,  // if then else elseif end for while do repeat until return break goto in
		Constant,        // constantes da API (math.pi, Component.Sprite ...)
		SelfVar,         // self
		Operator,
		Punctuation,
		Bracket1,
		Bracket2,
		Bracket3,
		Function,        // funcoes do usuario (declaracao e chamada)
		BuiltinFunction, // funcoes da biblioteca padrao / engine
		Variable,        // variaveis locais e globais
		Parameter,
		UnusedVariable,  // local/parametro nunca usado (esmaecido)
		Property,        // campo de tabela (a.b)
		Module,          // string, math, Input, Scene ...
		Label,
		Attribute,       // <const> <close>
		Count
	};

	// ------------------------------------------------------------------------
	//  Banco de dados de API (stdlib + API da engine)
	// ------------------------------------------------------------------------
	enum class MemberKind : uint8_t { Function, Method, Field, Constant };

	struct Param
	{
		std::string name;
		std::string type;                 // "number", "string", "GameObject", "any"...
		bool optional = false;
		std::vector<std::string> values;  // sugestoes de valor
		bool quoted = false;              // values sao literais de string?
		std::string doc;
	};

	struct Member
	{
		std::string name;
		MemberKind kind = MemberKind::Method;
		std::vector<Param> params;
		bool vararg = false;
		std::vector<std::string> returns; // tipos de retorno ("@argfield" = campo do 1o argumento)
		std::string type;                 // tipo do campo/constante
		std::string doc;
	};

	struct TypeInfo
	{
		std::string name;
		std::string doc;
		std::string parent;
		std::vector<Member> members;
		std::unordered_map<std::string, size_t> index;
	};

	struct GlobalInfo
	{
		std::string name;
		std::string type;   // tipo da variavel global ("" para funcoes)
		std::string doc;
		bool isFunction = false;
		Member fn;          // assinatura, se isFunction
	};

	struct CallbackInfo
	{
		std::string name;
		std::vector<Param> params;
		std::string doc;
	};

	class ApiDatabase
	{
	public:
		// "nome(p1: tipo, p2?: tipo, ...) -> ret1, ret2"
		static Member ParseSignature(const std::string& signature, MemberKind kind);

		void SetType(const std::string& name, const std::string& doc, const std::string& parent = "");
		void AddFunction(const std::string& owner, const std::string& signature, const std::string& doc);
		void AddMethod(const std::string& owner, const std::string& signature, const std::string& doc);
		void AddField(const std::string& owner, const std::string& name, const std::string& type,
			const std::string& doc, bool constant = false);
		void AddGlobalVariable(const std::string& name, const std::string& type, const std::string& doc);
		void AddCallback(const std::string& signature, const std::string& doc);
		void SetParamValues(const std::string& owner, const std::string& member, size_t paramIndex,
			const std::vector<std::string>& values, bool quoted);
		void Clear();

		// Avisar sobre variaveis globais nao definidas no arquivo nem na API?
		bool warnUndefinedGlobals = true;

		const TypeInfo* FindType(const std::string& name) const;
		const Member* FindMember(const std::string& type, const std::string& name) const; // percorre 'parent'
		void CollectMembers(const std::string& type, std::vector<const Member*>& out) const;
		const GlobalInfo* FindGlobal(const std::string& name) const;
		const CallbackInfo* FindCallback(const std::string& name) const;
		const std::vector<GlobalInfo>& Globals() const { return mGlobals; }
		const std::vector<CallbackInfo>& Callbacks() const { return mCallbacks; }

		// Singleton ja preenchido com a biblioteca padrao do Lua 5.5.
		static ApiDatabase& Global();
		static void RegisterStdlib(ApiDatabase& db);

	private:
		TypeInfo& TypeRef(const std::string& name);
		std::vector<TypeInfo> mTypes;
		std::unordered_map<std::string, size_t> mTypeIndex;
		std::vector<GlobalInfo> mGlobals;
		std::unordered_map<std::string, size_t> mGlobalIndex;
		std::vector<CallbackInfo> mCallbacks;
	};

	// ------------------------------------------------------------------------
	//  Tokens
	// ------------------------------------------------------------------------
	enum class T : uint8_t
	{
		Eof, Name, Number, String,
		And, Break, Do, Else, Elseif, End, False, For, Function, Global, Goto, If, In, Local,
		Nil, Not, Or, Repeat, Return, Then, True, Until, While,
		Plus, Minus, Star, Slash, DSlash, Percent, Caret, Hash, Amp, Tilde, Pipe, Shl, Shr,
		Concat, Dots, Eq, Ne, Le, Ge, Lt, Gt, Assign,
		LParen, RParen, LBrace, RBrace, LBracket, RBracket, DColon, Semi, Colon, Comma, Dot,
		Unknown
	};

	struct Token
	{
		T type = T::Eof;
		int start = 0;
		int end = 0;
	};

	// ------------------------------------------------------------------------
	//  Resultado da analise
	// ------------------------------------------------------------------------
	struct Diagnostic
	{
		enum Severity : uint8_t { Error, Warning, Hint };
		Severity severity = Error;
		int start = 0;
		int end = 0;
		std::string message;
	};

	struct Block
	{
		enum Kind : uint8_t { Func, If, While, For, Do, Repeat, Table, Paren, Index };
		Kind kind = Do;
		int openStart = 0, openEnd = 0;   // token que abre
		int headerEnd = 0;                // offset onde o corpo comeca (apos then/do/')'...)
		int closeStart = -1, closeEnd = -1;
		std::vector<std::pair<int, int>> middles; // else / elseif
		bool IsKeywordBlock() const { return kind <= Repeat; }
	};

	struct FieldInfo
	{
		std::string type;
		int funcIdx = -1;
		int declStart = -1;
	};

	struct FuncInfo
	{
		std::string name;
		std::vector<std::string> params;
		std::vector<std::string> paramTypes;
		bool vararg = false;
		bool isMethod = false;
		std::vector<std::string> returns;
		bool returnsSet = false;
		int declStart = -1;
		std::string doc;
		std::string owner;
	};

	struct Symbol
	{
		enum Kind : uint8_t { Local, Param, ForVar, LocalFunction };
		std::string name;
		Kind kind = Local;
		int declStart = 0, declEnd = 0;
		int visibleFrom = 0;
		int scope = 0;
		std::string type;
		bool typeStable = true;
		int funcIdx = -1;
		int reads = 0, writes = 0;
		bool isConst = false;
		bool isSelf = false;
		bool isTable = false;
		std::map<std::string, FieldInfo> fields;
		std::vector<int> refs;            // offsets (inicio do token) de todas as referencias
	};

	struct Scope { int start = 0; int end = 0; int parent = -1; };

	struct Callee
	{
		enum Kind : uint8_t { None, Api, User } kind = None;
		std::string owner;                // tipo dono ("" = global)
		std::string name;
		int funcIdx = -1;
		bool colon = false;               // chamada com ':'
	};

	struct CallInfo
	{
		int nameStart = 0;                // inicio do nome da funcao chamada (ou do '(')
		int open = 0;                     // offset do '('
		int close = -1;                   // offset do ')' (-1 se faltando)
		int end = 0;                      // fim do trecho analisado da chamada
		std::vector<int> commas;
		int argCount = 0;
		bool lastArgMulti = false;
		Callee callee;
	};

	struct NameRef
	{
		enum Kind : uint8_t { None, Local, Global, ApiGlobal, Member, Decl, Label, FieldDecl, DocName } kind = None;
		int symbol = -1;
		std::string owner;
		std::string member;
		int funcIdx = -1;
	};

	struct GlobalDef { std::string name; std::string type; int offset = 0; int funcIdx = -1; };

	struct Document
	{
		std::string text;
		std::vector<int> lineStarts;
		std::vector<uint8_t> styles;      // Style por byte
		std::vector<Diagnostic> diagnostics;
		std::vector<Block> blocks;
		int unclosedBlocks = 0;           // blocos de palavra-chave sem 'end'
		std::vector<int> bodyStarts;      // offsets logo apos then/do/else/repeat/')' de funcao/{ ( [ (para indentacao)

		std::vector<Token> tokens;
		std::vector<NameRef> nameRefs;    // paralelo a tokens
		std::vector<Scope> scopes;
		std::vector<Symbol> symbols;
		std::vector<FuncInfo> funcs;
		std::vector<CallInfo> calls;
		std::vector<GlobalDef> globals;
		std::unordered_set<std::string> memberNames;
		const ApiDatabase* api = nullptr;

		int LineOf(int offset) const;
		int ColumnOf(int offset) const;
		int OffsetOf(int line, int column) const;
		int LineCount() const { return (int)lineStarts.size(); }
		int TokenAt(int offset) const;     // token que contem offset (ou -1)
		int TokenBefore(int offset) const; // ultimo token que termina em <= offset (ou -1)
		int ScopeAt(int offset) const;
	};

	std::shared_ptr<Document> Analyze(const std::string& text, const ApiDatabase& api);

	// ------------------------------------------------------------------------
	//  Servicos
	// ------------------------------------------------------------------------
	enum class CompletionKind : int
	{
		Keyword = 0, Variable = 1, Reflection = 2, Snippet = 3, Function = 4, Method = 5,
		Property = 6, Module = 7, Constant = 8, Parameter = 9, Word = 10, Value = 11, Callback = 12
	};

	struct CompletionEntry
	{
		std::string text;        // texto exibido / usado para filtrar
		std::string insertText;  // vazio = text
		std::string detail;      // assinatura curta
		std::string doc;
		CompletionKind kind = CompletionKind::Word;
		bool snippet = false;
		int score = 0;
	};

	struct CompletionResult
	{
		std::vector<CompletionEntry> items;
		int replaceStart = 0;    // offset onde comeca o texto substituido
		int replaceEnd = 0;
		bool memberAccess = false;
		bool inString = false;
	};

	// 'manual' = Ctrl+Espaco (mostra tudo mesmo sem prefixo)
	CompletionResult Complete(const Document& doc, int cursor, bool manual);

	struct SignatureHelp
	{
		std::string name;                      // nome da funcao
		std::vector<std::string> paramLabels;  // "x: number"
		std::vector<std::string> returns;
		int activeParam = 0;
		bool vararg = false;
		std::string doc;
		std::string paramDoc;                  // doc do parametro ativo
		bool colon = false;
	};
	bool GetSignatureHelp(const Document& doc, int cursor, SignatureHelp& out);

	struct HoverInfo
	{
		std::string signature;
		std::string doc;
		int start = 0, end = 0;
	};
	bool GetHover(const Document& doc, int offset, HoverInfo& out);

	// Definicao de um simbolo local / funcao / campo declarado no arquivo.
	bool GetDefinition(const Document& doc, int offset, int& targetStart, int& targetEnd);

	// Todas as ocorrencias (inicio,fim) do simbolo sob 'offset' (local ou global do arquivo).
	std::vector<std::pair<int, int>> FindReferences(const Document& doc, int offset, std::string* nameOut = nullptr);

	// Nivel de indentacao de cada linha (0 = sem indentacao). -1 = nao alterar (dentro de string/comentario longo).
	std::vector<int> ComputeIndentation(const Document& doc);

	// Bloco que 'offset' (inicio de um token end/else/elseif/until/}/)/]) fecha ou continua; -1 se nenhum.
	int FindBlockForCloser(const Document& doc, int offset);

	// Pontuacao fuzzy (>= 0 casa; -1 nao casa).
	int FuzzyScore(const std::string& pattern, const std::string& candidate);

	// Nome do tipo para exibicao.
	std::string DisplayType(const Document& doc, const std::string& type);

	// Snippets padrao do Lua (usados pelo autocomplete).
	struct Snippet { const char* prefix; const char* label; const char* body; const char* doc; };
	const std::vector<Snippet>& Snippets();
}
