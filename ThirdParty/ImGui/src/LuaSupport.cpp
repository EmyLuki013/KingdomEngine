// LuaSupport.cpp  -  veja LuaSupport.h
#include "LuaSupport.h"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <cstring>

// ============================================================================
//  Parte 1: ApiDatabase + biblioteca padrao do Lua 5.5
// ============================================================================
namespace LuaSupport
{
	namespace
	{
		std::string Trim(const std::string& s)
		{
			size_t b = 0, e = s.size();
			while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) ++b;
			while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) --e;
			return s.substr(b, e - b);
		}

		std::vector<std::string> SplitTop(const std::string& s, char sep)
		{
			std::vector<std::string> out;
			std::string cur;
			int depth = 0;
			for (char c : s)
			{
				if (c == '(' || c == '<' || c == '{' || c == '[') ++depth;
				else if (c == ')' || c == '>' || c == '}' || c == ']') --depth;
				if (c == sep && depth == 0)
				{
					out.push_back(Trim(cur));
					cur.clear();
				}
				else
					cur.push_back(c);
			}
			if (!Trim(cur).empty() || !out.empty())
				out.push_back(Trim(cur));
			return out;
		}
	}

	Member ApiDatabase::ParseSignature(const std::string& signature, MemberKind kind)
	{
		Member m;
		m.kind = kind;
		const std::string sig = Trim(signature);
		const size_t open = sig.find('(');
		if (open == std::string::npos)
		{
			// "nome: tipo"
			const size_t colon = sig.find(':');
			if (colon == std::string::npos)
				m.name = Trim(sig);
			else
			{
				m.name = Trim(sig.substr(0, colon));
				m.type = Trim(sig.substr(colon + 1));
			}
			return m;
		}

		m.name = Trim(sig.substr(0, open));
		size_t close = std::string::npos;
		int depth = 0;
		for (size_t i = open; i < sig.size(); ++i)
		{
			if (sig[i] == '(') ++depth;
			else if (sig[i] == ')')
			{
				if (--depth == 0) { close = i; break; }
			}
		}
		if (close == std::string::npos)
			close = sig.size();

		const std::string inside = sig.substr(open + 1, close - open - 1);
		for (const std::string& raw : SplitTop(inside, ','))
		{
			if (raw.empty())
				continue;
			if (raw == "...")
			{
				m.vararg = true;
				continue;
			}
			Param p;
			const size_t colon = raw.find(':');
			std::string name = Trim(colon == std::string::npos ? raw : raw.substr(0, colon));
			if (!name.empty() && name.back() == '?')
			{
				p.optional = true;
				name.pop_back();
			}
			p.name = name;
			p.type = colon == std::string::npos ? "any" : Trim(raw.substr(colon + 1));
			m.params.push_back(std::move(p));
		}

		const size_t arrow = sig.find("->", close);
		if (arrow != std::string::npos)
		{
			for (const std::string& r : SplitTop(sig.substr(arrow + 2), ','))
				if (!r.empty())
					m.returns.push_back(r);
		}
		return m;
	}

	TypeInfo& ApiDatabase::TypeRef(const std::string& name)
	{
		auto it = mTypeIndex.find(name);
		if (it != mTypeIndex.end())
			return mTypes[it->second];
		mTypes.emplace_back();
		mTypes.back().name = name;
		mTypeIndex[name] = mTypes.size() - 1;
		return mTypes.back();
	}

	void ApiDatabase::SetType(const std::string& name, const std::string& doc, const std::string& parent)
	{
		TypeInfo& t = TypeRef(name);
		t.doc = doc;
		t.parent = parent;
	}

	static void PutMember(TypeInfo& t, Member&& m)
	{
		auto it = t.index.find(m.name);
		if (it != t.index.end())
		{
			t.members[it->second] = std::move(m);
			return;
		}
		t.index[m.name] = t.members.size();
		t.members.push_back(std::move(m));
	}

	void ApiDatabase::AddFunction(const std::string& owner, const std::string& signature, const std::string& doc)
	{
		Member m = ParseSignature(signature, MemberKind::Function);
		m.doc = doc;
		if (owner.empty())
		{
			GlobalInfo g;
			g.name = m.name;
			g.isFunction = true;
			g.doc = doc;
			g.fn = std::move(m);
			auto it = mGlobalIndex.find(g.name);
			if (it != mGlobalIndex.end())
				mGlobals[it->second] = std::move(g);
			else
			{
				mGlobalIndex[g.name] = mGlobals.size();
				mGlobals.push_back(std::move(g));
			}
			return;
		}
		PutMember(TypeRef(owner), std::move(m));
	}

	void ApiDatabase::AddMethod(const std::string& owner, const std::string& signature, const std::string& doc)
	{
		Member m = ParseSignature(signature, MemberKind::Method);
		m.doc = doc;
		PutMember(TypeRef(owner), std::move(m));
	}

	void ApiDatabase::AddField(const std::string& owner, const std::string& name, const std::string& type,
		const std::string& doc, bool constant)
	{
		Member m;
		m.name = name;
		m.kind = constant ? MemberKind::Constant : MemberKind::Field;
		m.type = type;
		m.doc = doc;
		PutMember(TypeRef(owner), std::move(m));
	}

	void ApiDatabase::AddGlobalVariable(const std::string& name, const std::string& type, const std::string& doc)
	{
		GlobalInfo g;
		g.name = name;
		g.type = type;
		g.doc = doc;
		auto it = mGlobalIndex.find(name);
		if (it != mGlobalIndex.end())
			mGlobals[it->second] = std::move(g);
		else
		{
			mGlobalIndex[name] = mGlobals.size();
			mGlobals.push_back(std::move(g));
		}
	}

	void ApiDatabase::AddCallback(const std::string& signature, const std::string& doc)
	{
		Member m = ParseSignature(signature, MemberKind::Function);
		CallbackInfo cb;
		cb.name = m.name;
		cb.params = m.params;
		cb.doc = doc;
		for (auto& c : mCallbacks)
			if (c.name == cb.name) { c = cb; return; }
		mCallbacks.push_back(std::move(cb));
	}

	void ApiDatabase::SetParamValues(const std::string& owner, const std::string& member, size_t paramIndex,
		const std::vector<std::string>& values, bool quoted)
	{
		Member* m = nullptr;
		if (owner.empty())
		{
			auto it = mGlobalIndex.find(member);
			if (it != mGlobalIndex.end())
				m = &mGlobals[it->second].fn;
		}
		else
		{
			auto ti = mTypeIndex.find(owner);
			if (ti != mTypeIndex.end())
			{
				TypeInfo& t = mTypes[ti->second];
				auto mi = t.index.find(member);
				if (mi != t.index.end())
					m = &t.members[mi->second];
			}
		}
		if (!m || paramIndex >= m->params.size())
			return;
		m->params[paramIndex].values = values;
		m->params[paramIndex].quoted = quoted;
	}

	void ApiDatabase::Clear()
	{
		mTypes.clear();
		mTypeIndex.clear();
		mGlobals.clear();
		mGlobalIndex.clear();
		mCallbacks.clear();
	}

	const TypeInfo* ApiDatabase::FindType(const std::string& name) const
	{
		auto it = mTypeIndex.find(name);
		return it == mTypeIndex.end() ? nullptr : &mTypes[it->second];
	}

	const Member* ApiDatabase::FindMember(const std::string& type, const std::string& name) const
	{
		std::string cur = type;
		for (int guard = 0; guard < 8 && !cur.empty(); ++guard)
		{
			const TypeInfo* t = FindType(cur);
			if (!t)
				return nullptr;
			auto it = t->index.find(name);
			if (it != t->index.end())
				return &t->members[it->second];
			cur = t->parent;
		}
		return nullptr;
	}

	void ApiDatabase::CollectMembers(const std::string& type, std::vector<const Member*>& out) const
	{
		std::unordered_set<std::string> seen;
		std::string cur = type;
		for (int guard = 0; guard < 8 && !cur.empty(); ++guard)
		{
			const TypeInfo* t = FindType(cur);
			if (!t)
				return;
			for (const Member& m : t->members)
				if (seen.insert(m.name).second)
					out.push_back(&m);
			cur = t->parent;
		}
	}

	const GlobalInfo* ApiDatabase::FindGlobal(const std::string& name) const
	{
		auto it = mGlobalIndex.find(name);
		return it == mGlobalIndex.end() ? nullptr : &mGlobals[it->second];
	}

	const CallbackInfo* ApiDatabase::FindCallback(const std::string& name) const
	{
		for (const auto& c : mCallbacks)
			if (c.name == name)
				return &c;
		return nullptr;
	}

	ApiDatabase& ApiDatabase::Global()
	{
		static ApiDatabase db;
		static bool inited = false;
		if (!inited)
		{
			inited = true;
			RegisterStdlib(db);
		}
		return db;
	}

	void ApiDatabase::RegisterStdlib(ApiDatabase& db)
	{
		// ---------------------------------------------------------------- base
		auto G = [&](const char* sig, const char* doc) { db.AddFunction("", sig, doc); };
		G("assert(v: any, message?: any, ...) -> any", "Gera um erro se `v` for falso (nil ou false); caso contrário devolve todos os argumentos.");
		G("collectgarbage(opt?: string, arg?: number) -> any", "Controla o coletor de lixo. `opt`: \"collect\", \"count\", \"step\", \"stop\", \"restart\", \"incremental\", \"generational\", \"isrunning\".");
		G("dofile(filename?: string) -> any", "Executa o arquivo Lua indicado e devolve seus resultados.");
		G("error(message: any, level?: number)", "Termina a última função protegida gerando `message` como erro. `level` indica onde o erro é reportado.");
		G("getmetatable(object: any) -> table", "Devolve a metatable de `object` (ou nil).");
		G("ipairs(t: table) -> function, table, number", "Itera sobre os pares (índice, valor) de 1 até o primeiro nil: `for i, v in ipairs(t) do`.");
		G("load(chunk: any, chunkname?: string, mode?: string, env?: table) -> function", "Compila um trecho de código Lua e devolve a função resultante (ou nil e uma mensagem de erro).");
		G("loadfile(filename?: string, mode?: string, env?: table) -> function", "Como `load`, mas lê o código de um arquivo.");
		G("next(table: table, index?: any) -> any, any", "Permite percorrer todos os campos de uma tabela.");
		G("pairs(t: table) -> function, table, nil", "Itera sobre todos os pares chave/valor de uma tabela: `for k, v in pairs(t) do`.");
		G("pcall(f: function, ...) -> boolean, any", "Chama `f` em modo protegido. Devolve `true` e os resultados, ou `false` e o erro.");
		G("print(...)", "Escreve os argumentos (convertidos com `tostring`) separados por tabulação.");
		G("rawequal(v1: any, v2: any) -> boolean", "Compara sem invocar metamétodos.");
		G("rawget(table: table, index: any) -> any", "Lê `table[index]` sem invocar metamétodos.");
		G("rawlen(v: any) -> number", "Tamanho de uma tabela ou string sem invocar metamétodos.");
		G("rawset(table: table, index: any, value: any) -> table", "Escreve `table[index] = value` sem invocar metamétodos.");
		G("require(modname: string) -> any", "Carrega um módulo e devolve o valor retornado por ele.");
		G("select(n: any, ...) -> any", "Com um número `n`, devolve os argumentos a partir do n-ésimo; com \"#\", devolve a quantidade de argumentos.");
		G("setmetatable(table: table, metatable: table) -> table", "Define a metatable de `table` e devolve a própria tabela.");
		G("tonumber(e: any, base?: number) -> number", "Converte `e` em número. Devolve nil se não for possível.");
		G("tostring(v: any) -> string", "Converte qualquer valor em string.");
		G("type(v: any) -> string", "Devolve o tipo de `v`: \"nil\", \"number\", \"string\", \"boolean\", \"table\", \"function\", \"thread\" ou \"userdata\".");
		G("warn(msg1: string, ...)", "Emite um aviso (warning).");
		G("xpcall(f: function, msgh: function, ...) -> boolean, any", "Como `pcall`, mas com um manipulador de mensagens de erro `msgh`.");
		db.AddGlobalVariable("_G", "table", "Tabela das variáveis globais.");
		db.AddGlobalVariable("_VERSION", "string", "Versão do Lua em execução.");

		// ------------------------------------------------------------ coroutine
		db.SetType("coroutine", "Biblioteca de corrotinas.");
		db.AddGlobalVariable("coroutine", "coroutine", "Biblioteca de corrotinas.");
		auto C = [&](const char* sig, const char* doc) { db.AddFunction("coroutine", sig, doc); };
		C("close(co: thread) -> boolean", "Fecha a corrotina `co`, encerrando suas variáveis pendentes.");
		C("create(f: function) -> thread", "Cria uma nova corrotina a partir da função `f`.");
		C("isyieldable(co?: thread) -> boolean", "Indica se a corrotina pode ceder (yield).");
		C("resume(co: thread, ...) -> boolean, any", "Inicia ou continua a execução da corrotina.");
		C("running() -> thread, boolean", "Devolve a corrotina em execução e se ela é a principal.");
		C("status(co: thread) -> string", "Estado da corrotina: \"running\", \"suspended\", \"normal\" ou \"dead\".");
		C("wrap(f: function) -> function", "Cria uma corrotina e devolve uma função que a retoma a cada chamada.");
		C("yield(...) -> any", "Suspende a corrotina atual devolvendo os valores para `resume`.");

		// ---------------------------------------------------------------- debug
		db.SetType("debug", "Biblioteca de depuração.");
		db.AddGlobalVariable("debug", "debug", "Biblioteca de depuração.");
		auto D = [&](const char* sig, const char* doc) { db.AddFunction("debug", sig, doc); };
		D("traceback(message?: any, level?: number) -> string", "Devolve a pilha de chamadas como string.");
		D("getinfo(f: any, what?: string) -> table", "Informações sobre uma função ou nível da pilha.");
		D("getlocal(f: any, local: number) -> string, any", "Nome e valor de uma variável local.");
		D("sethook(hook?: function, mask?: string, count?: number)", "Define uma função de hook.");
		D("gethook() -> function, string, number", "Devolve o hook atual.");
		D("getmetatable(value: any) -> table", "Metatable de qualquer valor (ignora __metatable).");
		D("setmetatable(value: any, table: table) -> any", "Define a metatable de qualquer valor.");
		D("getupvalue(f: function, up: number) -> string, any", "Nome e valor de um upvalue.");
		D("setupvalue(f: function, up: number, value: any) -> string", "Atribui um valor a um upvalue.");

		// ------------------------------------------------------------------- io
		db.SetType("io", "Biblioteca de entrada e saída de arquivos.");
		db.AddGlobalVariable("io", "io", "Biblioteca de entrada e saída de arquivos.");
		auto I = [&](const char* sig, const char* doc) { db.AddFunction("io", sig, doc); };
		I("close(file?: file) -> boolean", "Fecha um arquivo (ou a saída padrão).");
		I("flush()", "Grava os dados pendentes da saída padrão.");
		I("input(file?: any) -> file", "Define ou obtém o arquivo de entrada padrão.");
		I("lines(filename?: string, ...) -> function", "Itera sobre as linhas de um arquivo.");
		I("open(filename: string, mode?: string) -> file, string", "Abre um arquivo. `mode`: \"r\", \"w\", \"a\", \"r+\", \"w+\", \"a+\" (+ \"b\").");
		I("output(file?: any) -> file", "Define ou obtém o arquivo de saída padrão.");
		I("popen(prog: string, mode?: string) -> file", "Executa um programa e devolve um arquivo para ler/escrever.");
		I("read(...) -> any", "Lê da entrada padrão.");
		I("tmpfile() -> file", "Cria um arquivo temporário.");
		I("type(obj: any) -> string", "\"file\", \"closed file\" ou nil.");
		I("write(...) -> file", "Escreve na saída padrão.");
		db.AddField("io", "stdin", "file", "Entrada padrão.");
		db.AddField("io", "stdout", "file", "Saída padrão.");
		db.AddField("io", "stderr", "file", "Saída de erro padrão.");
		db.SetType("file", "Arquivo aberto com `io.open`.");
		auto FM = [&](const char* sig, const char* doc) { db.AddMethod("file", sig, doc); };
		FM("close() -> boolean", "Fecha o arquivo.");
		FM("flush()", "Grava os dados pendentes.");
		FM("lines(...) -> function", "Itera sobre as linhas do arquivo.");
		FM("read(...) -> any", "Lê dados do arquivo. Formatos: \"n\", \"l\", \"L\", \"a\" ou um número de bytes.");
		FM("seek(whence?: string, offset?: number) -> number", "Move/consulta a posição. `whence`: \"set\", \"cur\", \"end\".");
		FM("setvbuf(mode: string, size?: number) -> boolean", "Define o modo de buffer: \"no\", \"full\" ou \"line\".");
		FM("write(...) -> file", "Escreve valores no arquivo.");

		// ----------------------------------------------------------------- math
		db.SetType("math", "Funções matemáticas.");
		db.AddGlobalVariable("math", "math", "Funções matemáticas.");
		auto M = [&](const char* sig, const char* doc) { db.AddFunction("math", sig, doc); };
		M("abs(x: number) -> number", "Valor absoluto de `x`.");
		M("acos(x: number) -> number", "Arco cosseno (radianos).");
		M("asin(x: number) -> number", "Arco seno (radianos).");
		M("atan(y: number, x?: number) -> number", "Arco tangente de `y/x` (radianos), usando o sinal para achar o quadrante.");
		M("ceil(x: number) -> number", "Menor inteiro maior ou igual a `x`.");
		M("cos(x: number) -> number", "Cosseno (radianos).");
		M("deg(x: number) -> number", "Converte radianos em graus.");
		M("exp(x: number) -> number", "e elevado a `x`.");
		M("floor(x: number) -> number", "Maior inteiro menor ou igual a `x`.");
		M("fmod(x: number, y: number) -> number", "Resto da divisão de `x` por `y` (arredondando para zero).");
		M("log(x: number, base?: number) -> number", "Logaritmo de `x` na base dada (padrão: e).");
		M("max(x: number, ...) -> number", "Maior valor entre os argumentos.");
		M("min(x: number, ...) -> number", "Menor valor entre os argumentos.");
		M("modf(x: number) -> number, number", "Parte inteira e fracionária de `x`.");
		M("rad(x: number) -> number", "Converte graus em radianos.");
		M("random(m?: number, n?: number) -> number", "Número pseudoaleatório: sem argumentos em [0,1); com `m` em [1,m]; com `m` e `n` em [m,n].");
		M("randomseed(x?: number, y?: number)", "Define a semente do gerador aleatório.");
		M("sin(x: number) -> number", "Seno (radianos).");
		M("sqrt(x: number) -> number", "Raiz quadrada.");
		M("tan(x: number) -> number", "Tangente (radianos).");
		M("tointeger(x: any) -> number", "Converte `x` em inteiro, ou devolve nil (fail).");
		M("type(x: any) -> string", "\"integer\", \"float\" ou nil.");
		M("ult(m: number, n: number) -> boolean", "Compara dois inteiros como inteiros sem sinal.");
		db.AddField("math", "pi", "number", "O valor de π (3.14159...).", true);
		db.AddField("math", "huge", "number", "Valor de ponto flutuante infinito positivo.", true);
		db.AddField("math", "maxinteger", "number", "Maior inteiro representável.", true);
		db.AddField("math", "mininteger", "number", "Menor inteiro representável.", true);

		// ------------------------------------------------------------------- os
		db.SetType("os", "Funções do sistema operacional.");
		db.AddGlobalVariable("os", "os", "Funções do sistema operacional.");
		auto O = [&](const char* sig, const char* doc) { db.AddFunction("os", sig, doc); };
		O("clock() -> number", "Tempo de CPU usado pelo programa, em segundos.");
		O("date(format?: string, time?: number) -> any", "Data/hora formatada (ex.: \"%Y-%m-%d %H:%M:%S\"); com \"*t\" devolve uma tabela.");
		O("difftime(t2: number, t1: number) -> number", "Diferença em segundos entre dois tempos.");
		O("execute(command?: string) -> any", "Executa um comando do sistema.");
		O("exit(code?: any, close?: boolean)", "Encerra o programa.");
		O("getenv(varname: string) -> string", "Valor de uma variável de ambiente.");
		O("remove(filename: string) -> boolean, string", "Remove um arquivo.");
		O("rename(oldname: string, newname: string) -> boolean, string", "Renomeia um arquivo.");
		O("setlocale(locale?: string, category?: string) -> string", "Define a localidade do programa.");
		O("time(table?: table) -> number", "Hora atual (ou da tabela) em segundos desde a época.");
		O("tmpname() -> string", "Nome de arquivo temporário.");

		// -------------------------------------------------------------- package
		db.SetType("package", "Suporte a módulos (`require`).");
		db.AddGlobalVariable("package", "package", "Suporte a módulos (`require`).");
		db.AddField("package", "path", "string", "Caminho de busca de módulos Lua.");
		db.AddField("package", "cpath", "string", "Caminho de busca de módulos C.");
		db.AddField("package", "loaded", "table", "Tabela de módulos já carregados.");
		db.AddField("package", "preload", "table", "Tabela de carregadores de módulos.");
		db.AddField("package", "searchers", "table", "Tabela de funções de busca de módulos.");
		db.AddField("package", "config", "string", "Configuração de diretórios.");
		db.AddFunction("package", "loadlib(libname: string, funcname: string) -> function", "Liga o programa a uma biblioteca C.");
		db.AddFunction("package", "searchpath(name: string, path: string, sep?: string, rep?: string) -> string", "Procura `name` em `path`.");

		// --------------------------------------------------------------- string
		db.SetType("stringlib", "Funções de manipulação de strings.");
		db.AddGlobalVariable("string", "stringlib", "Funções de manipulação de strings.");
		db.SetType("string", "Valor de texto (string). Os métodos da biblioteca `string` podem ser chamados com `:`.");
		struct S { const char* lib; const char* method; const char* doc; };
		static const S strFuncs[] = {
			{ "byte(s: string, i?: number, j?: number) -> number", "byte(i?: number, j?: number) -> number", "Códigos numéricos dos caracteres de `s[i..j]`." },
			{ "char(...) -> string", nullptr, "Cria uma string a partir de códigos numéricos." },
			{ "dump(f: function, strip?: boolean) -> string", nullptr, "Representação binária de uma função." },
			{ "find(s: string, pattern: string, init?: number, plain?: boolean) -> number, number", "find(pattern: string, init?: number, plain?: boolean) -> number, number", "Procura `pattern` em `s`. Devolve início e fim (e capturas)." },
			{ "format(formatstring: string, ...) -> string", "format(...) -> string", "Formata argumentos como no printf do C: `%d` `%s` `%f` `%.2f` `%x` `%q`." },
			{ "gmatch(s: string, pattern: string, init?: number) -> function", "gmatch(pattern: string, init?: number) -> function", "Iterador sobre todas as ocorrências de `pattern`." },
			{ "gsub(s: string, pattern: string, repl: any, n?: number) -> string, number", "gsub(pattern: string, repl: any, n?: number) -> string, number", "Substitui ocorrências de `pattern` por `repl`." },
			{ "len(s: string) -> number", "len() -> number", "Tamanho da string em bytes." },
			{ "lower(s: string) -> string", "lower() -> string", "Converte para minúsculas." },
			{ "match(s: string, pattern: string, init?: number) -> string", "match(pattern: string, init?: number) -> string", "Primeira ocorrência (ou capturas) de `pattern`." },
			{ "pack(fmt: string, ...) -> string", nullptr, "Serializa valores em uma string binária." },
			{ "packsize(fmt: string) -> number", nullptr, "Tamanho de uma string produzida por `pack`." },
			{ "rep(s: string, n: number, sep?: string) -> string", "rep(n: number, sep?: string) -> string", "Repete `s` `n` vezes." },
			{ "reverse(s: string) -> string", "reverse() -> string", "Inverte a string." },
			{ "sub(s: string, i: number, j?: number) -> string", "sub(i: number, j?: number) -> string", "Substring de `i` até `j` (índices começam em 1; negativos contam do fim)." },
			{ "unpack(fmt: string, s: string, pos?: number) -> any", nullptr, "Desserializa valores de uma string binária." },
			{ "upper(s: string) -> string", "upper() -> string", "Converte para maiúsculas." },
		};
		for (const S& f : strFuncs)
		{
			db.AddFunction("stringlib", f.lib, f.doc);
			if (f.method)
				db.AddMethod("string", f.method, f.doc);
		}

		// ---------------------------------------------------------------- table
		db.SetType("table", "Funções de manipulação de tabelas.");
		db.AddGlobalVariable("table", "table", "Funções de manipulação de tabelas.");
		auto Tb = [&](const char* sig, const char* doc) { db.AddFunction("table", sig, doc); };
		Tb("concat(list: table, sep?: string, i?: number, j?: number) -> string", "Concatena os elementos de `list` separados por `sep`.");
		Tb("insert(list: table, pos: any, value?: any)", "Insere `value` em `list` (no fim, se `pos` for omitido).");
		Tb("move(a1: table, f: number, e: number, t: number, a2?: table) -> table", "Move elementos de `a1[f..e]` para `a2[t..]`.");
		Tb("pack(...) -> table", "Cria uma tabela com os argumentos e o campo `n`.");
		Tb("remove(list: table, pos?: number) -> any", "Remove e devolve o elemento na posição `pos` (padrão: o último).");
		Tb("sort(list: table, comp?: function)", "Ordena `list` no lugar. `comp(a, b)` deve devolver true se `a` vem antes de `b`.");
		Tb("unpack(list: table, i?: number, j?: number) -> any", "Devolve os elementos de `list[i..j]` como múltiplos valores.");

		// ----------------------------------------------------------------- utf8
		db.SetType("utf8", "Suporte a UTF-8.");
		db.AddGlobalVariable("utf8", "utf8", "Suporte a UTF-8.");
		auto U = [&](const char* sig, const char* doc) { db.AddFunction("utf8", sig, doc); };
		U("char(...) -> string", "Converte pontos de código em uma string UTF-8.");
		U("codepoint(s: string, i?: number, j?: number, lax?: boolean) -> number", "Pontos de código dos caracteres em `s[i..j]`.");
		U("codes(s: string, lax?: boolean) -> function", "Iterador (posição, ponto de código) sobre `s`.");
		U("len(s: string, i?: number, j?: number, lax?: boolean) -> number", "Número de caracteres UTF-8 em `s`.");
		U("offset(s: string, n: number, i?: number) -> number", "Posição em bytes do n-ésimo caractere.");
		db.AddField("utf8", "charpattern", "string", "Padrão que casa exatamente um caractere UTF-8.");
	}
}
// ============================================================================
//  Parte 2: Document helpers + Lexer
// ============================================================================
namespace LuaSupport
{
	int Document::LineOf(int offset) const
	{
		if (lineStarts.empty())
			return 0;
		int lo = 0, hi = (int)lineStarts.size() - 1;
		while (lo < hi)
		{
			const int mid = (lo + hi + 1) / 2;
			if (lineStarts[mid] <= offset)
				lo = mid;
			else
				hi = mid - 1;
		}
		return lo;
	}

	int Document::ColumnOf(int offset) const { return offset - lineStarts[LineOf(offset)]; }

	int Document::OffsetOf(int line, int column) const
	{
		if (lineStarts.empty())
			return 0;
		line = std::max(0, std::min(line, (int)lineStarts.size() - 1));
		const int lineEnd = line + 1 < (int)lineStarts.size() ? lineStarts[line + 1] - 1 : (int)text.size();
		return std::min(lineStarts[line] + std::max(0, column), lineEnd);
	}

	int Document::TokenAt(int offset) const
	{
		int lo = 0, hi = (int)tokens.size() - 1, found = -1;
		while (lo <= hi)
		{
			const int mid = (lo + hi) / 2;
			if (tokens[mid].start <= offset)
			{
				found = mid;
				lo = mid + 1;
			}
			else
				hi = mid - 1;
		}
		if (found >= 0 && offset < tokens[found].end && tokens[found].type != T::Eof)
			return found;
		return -1;
	}

	int Document::TokenBefore(int offset) const
	{
		int lo = 0, hi = (int)tokens.size() - 1, found = -1;
		while (lo <= hi)
		{
			const int mid = (lo + hi) / 2;
			if (tokens[mid].end <= offset && tokens[mid].type != T::Eof)
			{
				found = mid;
				lo = mid + 1;
			}
			else
				hi = mid - 1;
		}
		return found;
	}

	int Document::ScopeAt(int offset) const
	{
		int best = 0;
		for (int i = 0; i < (int)scopes.size(); ++i)
			if (scopes[i].start <= offset && offset <= scopes[i].end)
				best = i; // escopos sao criados em ordem de aninhamento: o ultimo que contem e o mais interno
		return best;
	}

	namespace
	{
		inline bool IsDigit(unsigned char c) { return c >= '0' && c <= '9'; }
		inline bool IsAlpha(unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c >= 0x80; }
		inline bool IsAlnum(unsigned char c) { return IsAlpha(c) || IsDigit(c); }
		inline bool IsHex(unsigned char c) { return IsDigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
		inline bool IsSpace(unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v'; }

		const std::unordered_map<std::string, T>& Keywords()
		{
			static const std::unordered_map<std::string, T> k = {
				{ "and", T::And }, { "break", T::Break }, { "do", T::Do }, { "else", T::Else }, { "elseif", T::Elseif },
				{ "end", T::End }, { "false", T::False }, { "for", T::For }, { "function", T::Function },
				{ "global", T::Global }, { "goto", T::Goto }, { "if", T::If }, { "in", T::In }, { "local", T::Local },
				{ "nil", T::Nil }, { "not", T::Not }, { "or", T::Or }, { "repeat", T::Repeat }, { "return", T::Return },
				{ "then", T::Then }, { "true", T::True }, { "until", T::Until }, { "while", T::While } };
			return k;
		}

		struct Lexer
		{
			Document& d;
			const std::string& s;
			int n;
			int pos = 0;
			struct Open { T type; int block; };
			std::vector<Open> stack;

			explicit Lexer(Document& doc) : d(doc), s(doc.text), n((int)doc.text.size()) {}

			void Paint(int a, int b, Style st)
			{
				a = std::max(a, 0);
				b = std::min(b, n);
				for (int i = a; i < b; ++i)
					d.styles[i] = (uint8_t)st;
			}

			void Emit(T type, int a, int b)
			{
				Token t;
				t.type = type;
				t.start = a;
				t.end = b;
				d.tokens.push_back(t);
			}

			void Error(int a, int b, const std::string& msg, Diagnostic::Severity sev = Diagnostic::Error)
			{
				Diagnostic g;
				g.severity = sev;
				g.start = a;
				g.end = std::max(b, a + 1);
				g.message = msg;
				d.diagnostics.push_back(std::move(g));
			}

			// '[' '='* '[' em p  ->  nivel (>= 0) ou -1
			int LongLevel(int p) const
			{
				if (p >= n || s[p] != '[')
					return -1;
				int q = p + 1, level = 0;
				while (q < n && s[q] == '=')
				{
					++level;
					++q;
				}
				return (q < n && s[q] == '[') ? level : -1;
			}

			// Devolve a posicao logo apos o fecho; 'closed' indica se encontrou.
			int SkipLong(int p, int level, bool& closed) const
			{
				int q = p + level + 2;
				while (q < n)
				{
					if (s[q] == ']')
					{
						int k = q + 1, eq = 0;
						while (k < n && s[k] == '=') { ++eq; ++k; }
						if (eq == level && k < n && s[k] == ']')
						{
							closed = true;
							return k + 1;
						}
					}
					++q;
				}
				closed = false;
				return n;
			}

			void PaintDocTags(int a, int b)
			{
				int p = a + 3;
				while (p < b && (s[p] == ' ' || s[p] == '\t')) ++p;
				if (p >= b || s[p] != '@')
					return;
				const int tagStart = p++;
				while (p < b && (IsAlnum((unsigned char)s[p]))) ++p;
				const std::string tag = s.substr(tagStart + 1, p - tagStart - 1);
				Paint(tagStart, p, Style::DocTag);
				auto skipSpaces = [&]() { while (p < b && (s[p] == ' ' || s[p] == '\t')) ++p; };
				auto word = [&](Style st)
				{
					skipSpaces();
					const int w = p;
					while (p < b && !IsSpace((unsigned char)s[p])) ++p;
					Paint(w, p, st);
				};
				if (tag == "param" || tag == "field")
				{
					word(Style::Parameter);
					word(Style::DocType);
				}
				else if (tag == "return" || tag == "type" || tag == "class" || tag == "alias" || tag == "extends" ||
					tag == "cast" || tag == "generic" || tag == "overload")
					word(Style::DocType);
			}

			void LexComment()
			{
				const int start = pos;
				if (pos + 2 < n && s[pos + 2] == '[')
				{
					const int level = LongLevel(pos + 2);
					if (level >= 0)
					{
						bool closed = false;
						const int end = SkipLong(pos + 2, level, closed);
						if (!closed)
							Error(start, start + level + 4, "Comentário longo não terminado");
						Paint(start, end, Style::Comment);
						pos = end;
						return;
					}
				}
				int end = pos;
				while (end < n && s[end] != '\n')
					++end;
				const bool doc = pos + 2 < n && s[pos + 2] == '-' && !(pos + 3 < n && s[pos + 3] == '-');
				Paint(start, end, doc ? Style::DocComment : Style::Comment);
				if (doc)
					PaintDocTags(start, end);
				pos = end;
			}

			void LexString(char quote)
			{
				const int start = pos++;
				bool closed = false;
				while (pos < n)
				{
					const char c = s[pos];
					if (c == quote)
					{
						++pos;
						closed = true;
						break;
					}
					if (c == '\n')
						break;
					if (c == '\\' && pos + 1 < n)
					{
						const int escStart = pos;
						const char e = s[pos + 1];
						pos += 2;
						if (e == 'x')
						{
							int k = 0;
							while (k < 2 && pos < n && IsHex((unsigned char)s[pos])) { ++pos; ++k; }
						}
						else if (e == 'u' && pos < n && s[pos] == '{')
						{
							while (pos < n && s[pos] != '}' && s[pos] != quote && s[pos] != '\n') ++pos;
							if (pos < n && s[pos] == '}') ++pos;
						}
						else if (IsDigit((unsigned char)e))
						{
							int k = 1;
							while (k < 3 && pos < n && IsDigit((unsigned char)s[pos])) { ++pos; ++k; }
						}
						else if (e == 'z')
						{
							while (pos < n && IsSpace((unsigned char)s[pos])) ++pos;
						}
						else if (e == '\r' && pos < n && s[pos] == '\n')
							++pos;
						Paint(escStart, pos, Style::Escape);
						continue;
					}
					++pos;
				}
				// pinta o corpo da string antes dos escapes ja pintados
				for (int i = start; i < pos; ++i)
					if (d.styles[i] != (uint8_t)Style::Escape)
						d.styles[i] = (uint8_t)Style::String;
				if (!closed)
					Error(start, pos, "Cadeia de caracteres não terminada");
				Emit(T::String, start, pos);
			}

			void LexNumber()
			{
				const int start = pos;
				if (s[pos] == '0' && pos + 1 < n && (s[pos + 1] == 'x' || s[pos + 1] == 'X'))
				{
					pos += 2;
					while (pos < n && (IsHex((unsigned char)s[pos]) || s[pos] == '.')) ++pos;
					if (pos < n && (s[pos] == 'p' || s[pos] == 'P'))
					{
						++pos;
						if (pos < n && (s[pos] == '+' || s[pos] == '-')) ++pos;
						while (pos < n && IsDigit((unsigned char)s[pos])) ++pos;
					}
				}
				else
				{
					while (pos < n && IsDigit((unsigned char)s[pos])) ++pos;
					if (pos < n && s[pos] == '.' && !(pos + 1 < n && s[pos + 1] == '.'))
					{
						++pos;
						while (pos < n && IsDigit((unsigned char)s[pos])) ++pos;
					}
					if (pos < n && (s[pos] == 'e' || s[pos] == 'E'))
					{
						++pos;
						if (pos < n && (s[pos] == '+' || s[pos] == '-')) ++pos;
						while (pos < n && IsDigit((unsigned char)s[pos])) ++pos;
					}
				}
				bool malformed = false;
				while (pos < n && IsAlnum((unsigned char)s[pos]))
				{
					malformed = true;
					++pos;
				}
				if (malformed)
					Error(start, pos, "Número malformado");
				Paint(start, pos, Style::Number);
				Emit(T::Number, start, pos);
			}

			void OpenBracket(T type, Block::Kind kind)
			{
				Block b;
				b.kind = kind;
				b.openStart = pos;
				b.openEnd = pos + 1;
				b.headerEnd = pos + 1;
				d.blocks.push_back(b);
				const int depth = (int)stack.size();
				Paint(pos, pos + 1, (Style)((int)Style::Bracket1 + depth % 3));
				stack.push_back({ type, (int)d.blocks.size() - 1 });
				Emit(type, pos, pos + 1);
				++pos;
			}

			void CloseBracket(T type, T matching)
			{
				int found = -1;
				for (int i = (int)stack.size() - 1; i >= 0; --i)
					if (stack[i].type == matching) { found = i; break; }
				if (found >= 0)
				{
					Block& b = d.blocks[stack[found].block];
					b.closeStart = pos;
					b.closeEnd = pos + 1;
					Paint(pos, pos + 1, (Style)((int)Style::Bracket1 + found % 3));
					stack.resize(found);
				}
				Emit(type, pos, pos + 1);
				++pos;
			}

			void Run()
			{
				d.styles.assign(n, (uint8_t)Style::Default);
				if (n > 0 && s[0] == '#')
				{
					int e = 0;
					while (e < n && s[e] != '\n') ++e;
					Paint(0, e, Style::Comment);
					pos = e;
				}

				while (pos < n)
				{
					const unsigned char c = (unsigned char)s[pos];
					if (IsSpace(c))
					{
						++pos;
						continue;
					}
					if (c == '-' && pos + 1 < n && s[pos + 1] == '-')
					{
						LexComment();
						continue;
					}
					if (IsAlpha(c))
					{
						const int start = pos;
						while (pos < n && IsAlnum((unsigned char)s[pos])) ++pos;
						const std::string word = s.substr(start, pos - start);
						auto it = Keywords().find(word);
						Emit(it == Keywords().end() ? T::Name : it->second, start, pos);
						continue;
					}
					if (IsDigit(c) || (c == '.' && pos + 1 < n && IsDigit((unsigned char)s[pos + 1])))
					{
						LexNumber();
						continue;
					}
					if (c == '"' || c == '\'')
					{
						LexString((char)c);
						continue;
					}
					if (c == '[')
					{
						const int level = LongLevel(pos);
						if (level >= 0)
						{
							const int start = pos;
							bool closed = false;
							const int end = SkipLong(pos, level, closed);
							if (!closed)
								Error(start, start + level + 2, "Cadeia longa não terminada");
							Paint(start, end, Style::String);
							Emit(T::String, start, end);
							pos = end;
							continue;
						}
						OpenBracket(T::LBracket, Block::Index);
						continue;
					}

					auto two = [&](char a, char b) { return c == (unsigned char)a && pos + 1 < n && s[pos + 1] == b; };
					auto op = [&](T type, int len, Style st)
					{
						Paint(pos, pos + len, st);
						Emit(type, pos, pos + len);
						pos += len;
					};

					if (c == '(') { OpenBracket(T::LParen, Block::Paren); continue; }
					if (c == '{') { OpenBracket(T::LBrace, Block::Table); continue; }
					if (c == ')') { CloseBracket(T::RParen, T::LParen); continue; }
					if (c == '}') { CloseBracket(T::RBrace, T::LBrace); continue; }
					if (c == ']') { CloseBracket(T::RBracket, T::LBracket); continue; }

					if (c == '.' && pos + 2 < n && s[pos + 1] == '.' && s[pos + 2] == '.') op(T::Dots, 3, Style::Operator);
					else if (two('.', '.')) op(T::Concat, 2, Style::Operator);
					else if (two('=', '=')) op(T::Eq, 2, Style::Operator);
					else if (two('~', '=')) op(T::Ne, 2, Style::Operator);
					else if (two('<', '=')) op(T::Le, 2, Style::Operator);
					else if (two('>', '=')) op(T::Ge, 2, Style::Operator);
					else if (two('/', '/')) op(T::DSlash, 2, Style::Operator);
					else if (two('<', '<')) op(T::Shl, 2, Style::Operator);
					else if (two('>', '>')) op(T::Shr, 2, Style::Operator);
					else if (two(':', ':')) op(T::DColon, 2, Style::Punctuation);
					else
					{
						switch (c)
						{
						case '+': op(T::Plus, 1, Style::Operator); break;
						case '-': op(T::Minus, 1, Style::Operator); break;
						case '*': op(T::Star, 1, Style::Operator); break;
						case '/': op(T::Slash, 1, Style::Operator); break;
						case '%': op(T::Percent, 1, Style::Operator); break;
						case '^': op(T::Caret, 1, Style::Operator); break;
						case '#': op(T::Hash, 1, Style::Operator); break;
						case '&': op(T::Amp, 1, Style::Operator); break;
						case '~': op(T::Tilde, 1, Style::Operator); break;
						case '|': op(T::Pipe, 1, Style::Operator); break;
						case '<': op(T::Lt, 1, Style::Operator); break;
						case '>': op(T::Gt, 1, Style::Operator); break;
						case '=': op(T::Assign, 1, Style::Operator); break;
						case ';': op(T::Semi, 1, Style::Punctuation); break;
						case ':': op(T::Colon, 1, Style::Punctuation); break;
						case ',': op(T::Comma, 1, Style::Punctuation); break;
						case '.': op(T::Dot, 1, Style::Punctuation); break;
						default:
							Emit(T::Unknown, pos, pos + 1);
							Error(pos, pos + 1, "Símbolo inesperado");
							++pos;
							break;
						}
					}
				}
				Emit(T::Eof, n, n);
			}
		};
	}
}
// ============================================================================
//  Parte 3: Analisador (parser tolerante + escopos + inferencia de tipos)
// ============================================================================
namespace LuaSupport
{
	namespace
	{
		bool StartsWith(const std::string& s, const char* prefix)
		{
			const size_t n = std::strlen(prefix);
			return s.size() >= n && s.compare(0, n, prefix) == 0;
		}

		bool IsApiPrimitive(const std::string& t)
		{
			return t == "number" || t == "string" || t == "boolean" || t == "table" || t == "function" ||
				t == "nil" || t == "thread" || t == "userdata";
		}

		// Procura simbolo visivel: 'scope' e o escopo do ponto de uso.
		int FindSymbol(const Document& d, const std::string& name, int scope, int offset)
		{
			for (int i = (int)d.symbols.size() - 1; i >= 0; --i)
			{
				const Symbol& s = d.symbols[i];
				if (s.name != name || s.visibleFrom > offset)
					continue;
				for (int sc = scope; sc >= 0; sc = d.scopes[sc].parent)
					if (sc == s.scope)
						return i;
			}
			return -1;
		}

		struct Ex
		{
			std::string type;
			std::vector<std::string> rets;
			bool isCall = false;
			bool isVararg = false;
			bool isCtor = false;
			bool isParenthesized = false;
			int sym = -1;
			std::string globalName;
			int funcIdx = -1;
			Callee callee;
			std::string rootName, fieldName;
			// alvo de atribuicao por membro: base.nome
			int baseSym = -1;
			std::string baseType;
			std::string memberName;
			int memberTok = -1;
			bool indexed = false;
			std::vector<std::pair<std::string, FieldInfo>> ctorFields;
		};

		struct MemberRes
		{
			bool found = false;
			bool closed = false;     // tipo totalmente conhecido (pode reportar membro inexistente)
			std::string type;
			Callee callee;
			int funcIdx = -1;
			const Member* api = nullptr;
		};

		class Analyzer
		{
		public:
			Analyzer(Document& doc, const ApiDatabase& db) : d(doc), api(db) {}

			void Run()
			{
				Lexer lexer(d);
				lexer.Run();
				d.nameRefs.assign(d.tokens.size(), NameRef());

				Scope root;
				root.start = 0;
				root.end = (int)d.text.size();
				root.parent = -1;
				d.scopes.push_back(root);
				curScope = 0;
				funcStack.push_back(-1);

				ParseBlock();
				while (Cur().type != T::Eof)
				{
					SyntaxError("Símbolo inesperado");
					Next();
					ParseBlock();
				}

				for (Block& b : d.blocks)
					if (b.IsKeywordBlock() && b.closeStart < 0)
						d.unclosedBlocks++;

				Finish();
			}

		private:
			Document& d;
			const ApiDatabase& api;
			int p = 0;
			int curScope = 0;
			std::vector<int> funcStack;
			bool hadSyntaxError = false;
			std::unordered_set<std::string> docGlobalNames;
			struct GlobalUse { int tok; std::string name; };
			std::vector<GlobalUse> globalUses;
			struct MemberUse { int tok; std::string owner; std::string name; bool symStable; };
			std::vector<MemberUse> memberUses;

			// ---------------------------------------------------------- tokens
			const Token& Cur() const { return d.tokens[p]; }
			const Token& PeekTok(int k) const
			{
				const int i = std::min(p + k, (int)d.tokens.size() - 1);
				return d.tokens[i];
			}
			bool Is(T t) const { return Cur().type == t; }
			void Next() { if (Cur().type != T::Eof) ++p; }
			bool Accept(T t)
			{
				if (Is(t)) { Next(); return true; }
				return false;
			}
			std::string TokText(int i) const
			{
				const Token& t = d.tokens[i];
				if (t.type == T::Eof)
					return "<eof>";
				std::string s = d.text.substr(t.start, std::min(t.end - t.start, 24));
				return s;
			}
			int PrevEnd() const { return p > 0 ? d.tokens[p - 1].end : 0; }

			void AddDiag(Diagnostic::Severity sev, int a, int b, const std::string& msg)
			{
				Diagnostic g;
				g.severity = sev;
				g.start = a;
				g.end = std::max(b, a + 1);
				g.message = msg;
				d.diagnostics.push_back(std::move(g));
			}

			void SyntaxError(const std::string& msg)
			{
				if (hadSyntaxError)
					return;
				hadSyntaxError = true;
				const Token& t = Cur();
				int a = t.start, b = t.end;
				std::string near;
				if (t.type == T::Eof)
				{
					near = "o fim do arquivo";
					a = std::max(0, (int)d.text.size() - 1);
					b = (int)d.text.size();
				}
				else
					near = "'" + TokText(p) + "'";
				AddDiag(Diagnostic::Error, a, b, msg + " perto de " + near);
			}

			bool Expect(T t, const char* what)
			{
				if (Accept(t))
					return true;
				SyntaxError(std::string("Esperado '") + what + "'");
				return false;
			}

			// ---------------------------------------------------------- escopos
			void PushScope(int start)
			{
				Scope s;
				s.start = start;
				s.end = (int)d.text.size();
				s.parent = curScope;
				d.scopes.push_back(s);
				curScope = (int)d.scopes.size() - 1;
			}
			void PopScope(int end)
			{
				d.scopes[curScope].end = std::max(end, d.scopes[curScope].start);
				if (d.scopes[curScope].parent >= 0)
					curScope = d.scopes[curScope].parent;
			}

			int Declare(const std::string& name, Symbol::Kind kind, int declStart, int declEnd, int visibleFrom,
				const std::string& type, int tok)
			{
				Symbol s;
				s.name = name;
				s.kind = kind;
				s.declStart = declStart;
				s.declEnd = declEnd;
				s.visibleFrom = visibleFrom;
				s.scope = curScope;
				s.type = type;
				d.symbols.push_back(std::move(s));
				const int idx = (int)d.symbols.size() - 1;
				if (tok >= 0)
				{
					d.nameRefs[tok].kind = NameRef::Decl;
					d.nameRefs[tok].symbol = idx;
				}
				return idx;
			}

			// ---------------------------------------------------------- blocos
			int OpenBlock(Block::Kind kind, const Token& opener)
			{
				Block b;
				b.kind = kind;
				b.openStart = opener.start;
				b.openEnd = opener.end;
				b.headerEnd = opener.end;
				d.blocks.push_back(b);
				return (int)d.blocks.size() - 1;
			}

			void SetHeaderEnd(int block, int offset)
			{
				d.blocks[block].headerEnd = offset;
				d.bodyStarts.push_back(offset);
			}

			void CloseBlock(int block, T closer, const char* closerName)
			{
				if (Is(closer))
				{
					d.blocks[block].closeStart = Cur().start;
					d.blocks[block].closeEnd = Cur().end;
					Next();
					return;
				}
				if (!hadSyntaxError)
				{
					hadSyntaxError = true;
					const Block& b = d.blocks[block];
					const std::string opener = d.text.substr(b.openStart, b.openEnd - b.openStart);
					AddDiag(Diagnostic::Error, b.openStart, b.openEnd,
						std::string("Esperado '") + closerName + "' para fechar '" + opener + "' da linha " +
						std::to_string(d.LineOf(b.openStart) + 1));
				}
			}

			static bool IsBlockEnd(T t)
			{
				return t == T::Eof || t == T::End || t == T::Else || t == T::Elseif || t == T::Until;
			}

			// ---------------------------------------------------------- comentarios
			std::string LeadingComment(int offset, std::map<std::string, std::string>* params, std::string* ret)
			{
				std::vector<std::string> lines;
				int line = d.LineOf(offset) - 1;
				while (line >= 0)
				{
					const int a = d.lineStarts[line];
					const int b = line + 1 < (int)d.lineStarts.size() ? d.lineStarts[line + 1] - 1 : (int)d.text.size();
					int i = a;
					while (i < b && (d.text[i] == ' ' || d.text[i] == '\t')) ++i;
					if (!(i + 1 < b && d.text[i] == '-' && d.text[i + 1] == '-') || (i + 3 < b && d.text[i + 2] == '[' && (d.text[i + 3] == '[' || d.text[i + 3] == '=')))
						break;
					while (i < b && d.text[i] == '-') ++i;
					while (i < b && (d.text[i] == ' ' || d.text[i] == '\t')) ++i;
					std::string content = d.text.substr(i, b - i);
					while (!content.empty() && (content.back() == '\r' || content.back() == ' '))
						content.pop_back();
					lines.push_back(content);
					--line;
				}
				std::reverse(lines.begin(), lines.end());
				std::string out;
				for (const std::string& l : lines)
				{
					if (!l.empty() && l[0] == '@')
					{
						// @param nome tipo   /  @return tipo
						std::vector<std::string> w;
						std::string cur;
						for (char c : l)
						{
							if (c == ' ' || c == '\t')
							{
								if (!cur.empty()) { w.push_back(cur); cur.clear(); }
							}
							else cur.push_back(c);
						}
						if (!cur.empty()) w.push_back(cur);
						if (params && w.size() >= 3 && w[0] == "@param")
						{
							std::string name = w[1];
							if (!name.empty() && name.back() == '?') name.pop_back();
							(*params)[name] = w[2];
						}
						else if (ret && w.size() >= 2 && w[0] == "@return" && ret->empty())
							*ret = w[1];
						continue;
					}
					if (!out.empty()) out += "\n";
					out += l;
				}
				return out;
			}

			// ---------------------------------------------------------- tipos
			static int ShapeIndex(const Document& doc, const std::string& type)
			{
				if (!StartsWith(type, "@sym:"))
					return -1;
				const int idx = std::atoi(type.c_str() + 5);
				return idx >= 0 && idx < (int)doc.symbols.size() ? idx : -1;
			}

			std::string NormalizeApiType(const std::string& t) const
			{
				if (t == "any" || t == "nil" || t.empty())
					return "";
				return t;
			}

			MemberRes ResolveMember(const std::string& type, const std::string& name) const
			{
				MemberRes r;
				const int shape = ShapeIndex(d, type);
				if (shape >= 0)
				{
					const Symbol& s = d.symbols[shape];
					auto it = s.fields.find(name);
					if (it != s.fields.end())
					{
						r.found = true;
						r.type = it->second.type;
						r.funcIdx = it->second.funcIdx;
						if (r.funcIdx >= 0)
						{
							r.callee.kind = Callee::User;
							r.callee.funcIdx = r.funcIdx;
							r.callee.name = name;
							r.type = "function";
						}
					}
					return r;
				}
				if (type.empty())
					return r;
				const TypeInfo* ti = api.FindType(type);
				if (!ti)
					return r;
				r.closed = true;
				const Member* m = api.FindMember(type, name);
				if (!m)
					return r;
				r.found = true;
				r.api = m;
				if (m->kind == MemberKind::Function || m->kind == MemberKind::Method)
				{
					r.type = "function";
					r.callee.kind = Callee::Api;
					r.callee.owner = type;
					r.callee.name = name;
				}
				else
					r.type = NormalizeApiType(m->type);
				return r;
			}

			std::vector<std::string> CallReturns(const Callee& c, const std::vector<Ex>& args) const
			{
				std::vector<std::string> out;
				if (c.kind == Callee::User && c.funcIdx >= 0 && c.funcIdx < (int)d.funcs.size())
				{
					for (const std::string& r : d.funcs[c.funcIdx].returns)
						out.push_back(r);
					return out;
				}
				if (c.kind != Callee::Api)
					return out;
				const Member* m = nullptr;
				if (c.owner.empty())
				{
					const GlobalInfo* g = api.FindGlobal(c.name);
					if (g && g->isFunction)
						m = &g->fn;
				}
				else
					m = api.FindMember(c.owner, c.name);
				if (!m)
					return out;
				for (const std::string& r : m->returns)
				{
					if (r == "@argfield")
					{
						std::string t;
						if (!args.empty() && !args[0].fieldName.empty() && api.FindType(args[0].fieldName))
							t = args[0].fieldName;
						out.push_back(t);
					}
					else
						out.push_back(NormalizeApiType(r));
				}
				return out;
			}

			// ---------------------------------------------------------- expressoes
			static int BinaryLeft(T t)
			{
				switch (t)
				{
				case T::Or: return 1;
				case T::And: return 2;
				case T::Lt: case T::Gt: case T::Le: case T::Ge: case T::Ne: case T::Eq: return 3;
				case T::Pipe: return 4;
				case T::Tilde: return 5;
				case T::Amp: return 6;
				case T::Shl: case T::Shr: return 7;
				case T::Concat: return 9;
				case T::Plus: case T::Minus: return 10;
				case T::Star: case T::Slash: case T::DSlash: case T::Percent: return 11;
				case T::Caret: return 14;
				default: return -1;
				}
			}
			static int BinaryRight(T t) { return t == T::Concat ? 8 : t == T::Caret ? 13 : BinaryLeft(t); }

			Ex ParseExpr(int limit = 0)
			{
				Ex left;
				const T t = Cur().type;
				if (t == T::Not || t == T::Minus || t == T::Hash || t == T::Tilde)
				{
					Next();
					Ex operand = ParseExpr(12);
					left = Ex();
					left.type = t == T::Not ? "boolean" : "number";
					(void)operand;
				}
				else
					left = ParseSimpleExpr();

				for (;;)
				{
					const T op = Cur().type;
					const int lp = BinaryLeft(op);
					if (lp < 0 || lp <= limit)
						break;
					Next();
					Ex right = ParseExpr(BinaryRight(op));
					Ex res;
					switch (op)
					{
					case T::Or:
						res.type = (!left.type.empty() && left.type != "nil") ? left.type : right.type;
						res.funcIdx = left.funcIdx >= 0 ? left.funcIdx : right.funcIdx;
						break;
					case T::And: res.type = right.type; break;
					case T::Lt: case T::Gt: case T::Le: case T::Ge: case T::Ne: case T::Eq: res.type = "boolean"; break;
					case T::Concat: res.type = "string"; break;
					default: res.type = "number"; break;
					}
					left = std::move(res);
				}
				return left;
			}

			Ex ParseSimpleExpr()
			{
				Ex e;
				switch (Cur().type)
				{
				case T::Number: e.type = "number"; Next(); return e;
				case T::String: e.type = "string"; Next(); return e;
				case T::Nil: e.type = "nil"; Next(); return e;
				case T::True: case T::False: e.type = "boolean"; Next(); return e;
				case T::Dots:
					e.isVararg = true;
					Next();
					return e;
				case T::Function:
				{
					const int fTok = p;
					Next();
					const int idx = ParseFuncBody(fTok, false, "", -1, -1, "");
					e.type = "function";
					e.funcIdx = idx;
					return e;
				}
				case T::LBrace:
					return ParseTable();
				default:
					return ParseSuffixed();
				}
			}

			Ex ParseTable()
			{
				Ex e;
				e.type = "table";
				e.isCtor = true;
				Next(); // '{'
				while (!Is(T::RBrace) && !Is(T::Eof))
				{
					const int before = p;
					if (Is(T::LBracket))
					{
						Next();
						ParseExpr();
						Expect(T::RBracket, "]");
						Expect(T::Assign, "=");
						ParseExpr();
					}
					else if (Is(T::Name) && PeekTok(1).type == T::Assign)
					{
						const int tok = p;
						const std::string name = TokText(p);
						Next();
						Next();
						Ex v = ParseExpr();
						d.nameRefs[tok].kind = NameRef::FieldDecl;
						d.nameRefs[tok].funcIdx = v.funcIdx;
						FieldInfo fi;
						fi.type = v.funcIdx >= 0 ? "function" : (v.type == "nil" ? "" : v.type);
						fi.funcIdx = v.funcIdx;
						fi.declStart = d.tokens[tok].start;
						e.ctorFields.push_back({ name, fi });
					}
					else
						ParseExpr();

					if (!Accept(T::Comma) && !Accept(T::Semi))
						break;
					if (p == before)
						break;
				}
				if (!Accept(T::RBrace))
					SyntaxError("Esperado '}'");
				return e;
			}

			Ex MakePrimaryName(int tok)
			{
				Ex e;
				const std::string name = TokText(tok);
				const int off = d.tokens[tok].start;
				const int sym = FindSymbol(d, name, curScope, off);
				NameRef& ref = d.nameRefs[tok];
				if (sym >= 0)
				{
					Symbol& s = d.symbols[sym];
					s.reads++;
					s.refs.push_back(off);
					ref.kind = NameRef::Local;
					ref.symbol = sym;
					e.sym = sym;
					e.type = (s.isTable && (s.type.empty() || s.type == "table")) ? "@sym:" + std::to_string(sym) : s.type;
					e.funcIdx = s.funcIdx;
					if (s.funcIdx >= 0 || s.type == "function")
					{
						e.callee.kind = Callee::User;
						e.callee.funcIdx = s.funcIdx;
						e.callee.name = name;
					}
					return e;
				}

				e.globalName = name;
				e.rootName = name;
				if (const GlobalInfo* g = api.FindGlobal(name))
				{
					ref.kind = NameRef::ApiGlobal;
					ref.member = name;
					if (g->isFunction)
					{
						e.type = "function";
						e.callee.kind = Callee::Api;
						e.callee.owner = "";
						e.callee.name = name;
					}
					else
						e.type = NormalizeApiType(g->type);
					return e;
				}

				ref.kind = NameRef::Global;
				ref.member = name;
				globalUses.push_back({ tok, name });
				for (int i = (int)d.globals.size() - 1; i >= 0; --i)
					if (d.globals[i].name == name)
					{
						e.type = d.globals[i].type;
						e.funcIdx = d.globals[i].funcIdx;
						if (e.funcIdx >= 0)
						{
							e.callee.kind = Callee::User;
							e.callee.funcIdx = e.funcIdx;
							e.callee.name = name;
						}
						break;
					}
				return e;
			}

			Ex ParsePrimary()
			{
				if (Is(T::Global))
					d.tokens[p].type = T::Name;
				if (Is(T::Name))
				{
					const int tok = p;
					Next();
					return MakePrimaryName(tok);
				}
				if (Is(T::LParen))
				{
					Next();
					Ex inner = ParseExpr();
					Expect(T::RParen, ")");
					inner.isParenthesized = true;
					inner.isCall = false;
					inner.rets.clear();
					inner.baseSym = -1;
					inner.memberTok = -1;
					return inner;
				}
				SyntaxError("Símbolo inesperado");
				return Ex();
			}

			void RecordMemberUse(int tok, const std::string& owner, const std::string& name, bool stable)
			{
				MemberUse u;
				u.tok = tok;
				u.owner = owner;
				u.name = name;
				u.symStable = stable;
				memberUses.push_back(std::move(u));
			}

			Ex ParseSuffixed()
			{
				const int firstTok = p;
				Ex e = ParsePrimary();
				for (;;)
				{
					switch (Cur().type)
					{
					case T::Dot:
					{
						Next();
						if (!Is(T::Name))
						{
							SyntaxError("Esperado nome");
							return e;
						}
						const int tok = p;
						const std::string name = TokText(p);
						Next();
						d.memberNames.insert(name);
						Ex m;
						MemberRes r = ResolveMember(e.type, name);
						const bool stable = e.sym < 0 || d.symbols[e.sym].typeStable;
						NameRef& ref = d.nameRefs[tok];
						ref.kind = NameRef::Member;
						ref.owner = e.type;
						ref.member = name;
						ref.funcIdx = r.funcIdx;
						if (r.closed && !r.found)
							RecordMemberUse(tok, e.type, name, stable);
						m.type = r.type;
						m.callee = r.callee;
						m.funcIdx = r.funcIdx;
						m.rootName = e.rootName;
						m.fieldName = name;
						m.baseSym = e.sym >= 0 ? e.sym : -1;
						m.baseType = e.type;
						m.memberName = name;
						m.memberTok = tok;
						e = std::move(m);
						break;
					}
					case T::LBracket:
					{
						Next();
						ParseExpr();
						Expect(T::RBracket, "]");
						Ex m;
						m.indexed = true;
						e = std::move(m);
						break;
					}
					case T::Colon:
					{
						Next();
						if (!Is(T::Name))
						{
							SyntaxError("Esperado nome");
							return e;
						}
						const int tok = p;
						const std::string name = TokText(p);
						Next();
						d.memberNames.insert(name);
						MemberRes r = ResolveMember(e.type, name);
						const bool stable = e.sym < 0 || d.symbols[e.sym].typeStable;
						NameRef& ref = d.nameRefs[tok];
						ref.kind = NameRef::Member;
						ref.owner = e.type;
						ref.member = name;
						ref.funcIdx = r.funcIdx;
						if (r.closed && !r.found)
							RecordMemberUse(tok, e.type, name, stable);
						Ex fn;
						fn.type = r.type;
						fn.callee = r.callee;
						fn.funcIdx = r.funcIdx;
						fn.rootName = e.rootName;
						fn.fieldName = name;
						e = ParseCall(fn, tok, true);
						break;
					}
					case T::LParen:
					case T::String:
					case T::LBrace:
					{
						// Lua nao permite que uma chamada comece em nova linha ambigua, mas aceitamos.
						const int nameTok = (p > firstTok && d.tokens[p - 1].type == T::Name) ? p - 1 : -1;
						Ex fn = e;
						e = ParseCall(fn, nameTok, false);
						break;
					}
					default:
						return e;
					}
				}
			}

			Ex ParseCall(Ex fn, int nameTok, bool colon)
			{
				CallInfo ci;
				ci.nameStart = nameTok >= 0 ? d.tokens[nameTok].start : Cur().start;
				ci.callee = fn.callee;
				ci.callee.colon = colon;
				std::vector<Ex> args;
				if (Is(T::LParen))
				{
					ci.open = Cur().start;
					Next();
					if (!Is(T::RParen))
					{
						for (;;)
						{
							const int before = p;
							Ex a = ParseExpr();
							args.push_back(a);
							ci.lastArgMulti = a.isCall || a.isVararg;
							if (Is(T::Comma))
							{
								ci.commas.push_back(Cur().start);
								Next();
								if (p == before) break;
								continue;
							}
							break;
						}
					}
					if (Is(T::RParen))
					{
						ci.close = Cur().start;
						ci.end = Cur().end;
						Next();
					}
					else
					{
						ci.close = -1;
						ci.end = Is(T::Eof) ? (int)d.text.size() : Cur().start;
						SyntaxError("Esperado ')'");
					}
				}
				else if (Is(T::String))
				{
					ci.open = Cur().start;
					ci.close = Cur().end;
					ci.end = Cur().end;
					Ex a;
					a.type = "string";
					args.push_back(a);
					Next();
				}
				else if (Is(T::LBrace))
				{
					ci.open = Cur().start;
					Ex a = ParseTable();
					args.push_back(a);
					ci.close = PrevEnd();
					ci.end = PrevEnd();
				}
				ci.argCount = (int)args.size();
				CheckCall(ci, args, nameTok);
				d.calls.push_back(ci);

				Ex res;
				res.isCall = true;
				res.rets = CallReturns(ci.callee, args);
				res.type = res.rets.empty() ? "" : res.rets[0];
				res.rootName = fn.rootName;
				return res;
			}

			void CheckCall(const CallInfo& ci, const std::vector<Ex>& args, int nameTok)
			{
				if (ci.callee.kind != Callee::Api)
					return;
				const Member* m = nullptr;
				if (ci.callee.owner.empty())
				{
					const GlobalInfo* g = api.FindGlobal(ci.callee.name);
					if (g && g->isFunction)
						m = &g->fn;
				}
				else
					m = api.FindMember(ci.callee.owner, ci.callee.name);
				if (!m)
					return;

				const int a = nameTok >= 0 ? d.tokens[nameTok].start : ci.open;
				const int b = nameTok >= 0 ? d.tokens[nameTok].end : ci.open + 1;
				if (m->kind == MemberKind::Method && !ci.callee.colon)
				{
					AddDiag(Diagnostic::Warning, a, b, "'" + m->name + "' é um método: chame com ':' (objeto:" + m->name + "(...))");
					return;
				}
				if (m->kind == MemberKind::Function && ci.callee.colon && !ci.callee.owner.empty())
				{
					AddDiag(Diagnostic::Warning, a, b, "'" + m->name + "' é uma função: chame com '.' (" + ci.callee.owner + "." + m->name + "(...))");
					return;
				}

				int required = 0;
				for (const Param& pr : m->params)
					if (!pr.optional)
						++required;
				if (!ci.lastArgMulti && ci.argCount < required)
				{
					AddDiag(Diagnostic::Warning, a, b,
						"Argumentos insuficientes para '" + m->name + "': esperado " + std::to_string(required) +
						", recebido " + std::to_string(ci.argCount));
					return;
				}
				for (size_t i = 0; i < args.size() && i < m->params.size(); ++i)
				{
					const std::string& want = m->params[i].type;
					const std::string& got = args[i].type;
					if (got.empty() || want.empty() || args[i].isCall || args[i].sym >= 0)
						continue;
					const bool wantNum = want == "number";
					const bool wantStr = want == "string";
					const bool gotBad = got == "boolean" || got == "table" || StartsWith(got, "@sym:") || got == "function" || got == "nil";
					if ((wantNum || wantStr) && gotBad && !(got == "nil" && m->params[i].optional))
					{
						// posicao do argumento nao e rastreada; sinaliza na chamada
						AddDiag(Diagnostic::Warning, a, b,
							"Argumento #" + std::to_string(i + 1) + " de '" + m->name + "' deveria ser " + want + ", mas é " + got);
						return;
					}
				}
			}

			std::vector<Ex> ParseExprList()
			{
				std::vector<Ex> list;
				list.push_back(ParseExpr());
				while (Accept(T::Comma))
					list.push_back(ParseExpr());
				return list;
			}

			// tipo atribuido ao i-esimo alvo de uma lista de expressoes
			static std::string TypeForTarget(const std::vector<Ex>& exprs, size_t i)
			{
				if (exprs.empty())
					return "";
				if (i < exprs.size())
				{
					const Ex& e = exprs[i];
					if (e.type == "nil")
						return "";
					return e.type;
				}
				const Ex& last = exprs.back();
				if (last.isCall)
				{
					const size_t k = i - (exprs.size() - 1);
					if (k < last.rets.size())
						return last.rets[k];
				}
				return "";
			}

			// ---------------------------------------------------------- funcoes
			int ParseFuncBody(int functionTok, bool isMethod, const std::string& name, int ownerSym,
				int declStart, const std::string& ownerName)
			{
				FuncInfo fi;
				fi.name = name;
				fi.isMethod = isMethod;
				fi.owner = ownerName;
				fi.declStart = declStart >= 0 ? declStart : d.tokens[functionTok].start;
				std::map<std::string, std::string> annotated;
				std::string annotatedRet;
				fi.doc = LeadingComment(d.tokens[functionTok].start, &annotated, &annotatedRet);
				if (!annotatedRet.empty())
					fi.returns.push_back(annotatedRet), fi.returnsSet = true;
				d.funcs.push_back(fi);
				const int fidx = (int)d.funcs.size() - 1;

				const int block = OpenBlock(Block::Func, d.tokens[functionTok]);
				const CallbackInfo* cb = (!name.empty() && ownerName.empty() && !isMethod) ? api.FindCallback(name) : nullptr;

				PushScope(Cur().start);
				if (!Is(T::LParen))
				{
					SyntaxError("Esperado '('");
				}
				else
					Next();

				if (isMethod)
				{
					fi_params_push(fidx, "self", ownerSym >= 0 ? "@sym:" + std::to_string(ownerSym) : "");
					const int s = Declare("self", Symbol::Param, -1, -1, Cur().start, ownerSym >= 0 ? "@sym:" + std::to_string(ownerSym) : "", -1);
					d.symbols[s].isSelf = true;
					d.symbols[s].reads = 1; // nunca esmaecer
				}

				size_t paramIndex = 0;
				while (Is(T::Name) || Is(T::Dots) || Is(T::Global))
				{
					if (Is(T::Dots))
					{
						d.funcs[fidx].vararg = true;
						Next();
						break;
					}
					const int tok = p;
					d.tokens[tok].type = T::Name;
					const std::string pname = TokText(tok);
					Next();
					std::string ptype;
					auto an = annotated.find(pname);
					if (an != annotated.end() && (api.FindType(an->second) || IsApiPrimitive(an->second)))
						ptype = an->second;
					else if (cb && paramIndex < cb->params.size())
						ptype = NormalizeApiType(cb->params[paramIndex].type);
					fi_params_push(fidx, pname, ptype);
					const int s = Declare(pname, Symbol::Param, d.tokens[tok].start, d.tokens[tok].end, d.tokens[tok].end, ptype, tok);
					if (pname == "self")
					{
						d.symbols[s].isSelf = true;
						d.symbols[s].reads = 1;
					}
					++paramIndex;
					if (!Accept(T::Comma))
						break;
				}
				if (Is(T::RParen))
				{
					SetHeaderEnd(block, Cur().end);
					Next();
				}
				else
				{
					SyntaxError("Esperado ')'");
					SetHeaderEnd(block, PrevEnd());
				}

				funcStack.push_back(fidx);
				ParseBlock();
				funcStack.pop_back();
				PopScope(Cur().start);
				CloseBlock(block, T::End, "end");
				return fidx;
			}

			void fi_params_push(int fidx, const std::string& name, const std::string& type)
			{
				d.funcs[fidx].params.push_back(name);
				d.funcs[fidx].paramTypes.push_back(type);
			}

			// ---------------------------------------------------------- statements
			void ParseBlock()
			{
				while (!IsBlockEnd(Cur().type))
				{
					const int before = p;
					const bool wasReturn = Is(T::Return);
					ParseStatement();
					if (p == before)
					{
						SyntaxError("Símbolo inesperado");
						Next();
					}
					if (wasReturn)
						break;
				}
			}

			void ParseStatement()
			{
				switch (Cur().type)
				{
				case T::Semi: Next(); return;
				case T::If: ParseIf(); return;
				case T::While: ParseWhile(); return;
				case T::Do: ParseDo(); return;
				case T::For: ParseFor(); return;
				case T::Repeat: ParseRepeat(); return;
				case T::Function: ParseFunctionStat(); return;
				case T::Local: ParseLocal(); return;
				case T::Global:
					if (PeekTok(1).type == T::Function || PeekTok(1).type == T::Name || PeekTok(1).type == T::Lt || PeekTok(1).type == T::Star)
					{
						ParseGlobalDecl();
						return;
					}
					d.tokens[p].type = T::Name;
					ParseExprStat();
					return;
				case T::Return: ParseReturn(); return;
				case T::Break: Next(); return;
				case T::Goto:
				{
					Next();
					if (Is(T::Name))
					{
						d.nameRefs[p].kind = NameRef::Label;
						Next();
					}
					else
						SyntaxError("Esperado nome");
					return;
				}
				case T::DColon:
				{
					Next();
					if (Is(T::Name))
					{
						d.nameRefs[p].kind = NameRef::Label;
						Next();
					}
					else
						SyntaxError("Esperado nome");
					Expect(T::DColon, "::");
					return;
				}
				default:
					ParseExprStat();
					return;
				}
			}

			void ParseIf()
			{
				const int block = OpenBlock(Block::If, Cur());
				Next();
				ParseExpr();
				if (Is(T::Then))
				{
					SetHeaderEnd(block, Cur().end);
					Next();
				}
				else
					SyntaxError("Esperado 'then'");
				PushScope(PrevEnd());
				ParseBlock();
				PopScope(Cur().start);
				while (Is(T::Elseif))
				{
					d.blocks[block].middles.push_back({ Cur().start, Cur().end });
					Next();
					ParseExpr();
					if (Is(T::Then))
					{
						d.bodyStarts.push_back(Cur().end);
						Next();
					}
					else
						SyntaxError("Esperado 'then'");
					PushScope(PrevEnd());
					ParseBlock();
					PopScope(Cur().start);
				}
				if (Is(T::Else))
				{
					d.blocks[block].middles.push_back({ Cur().start, Cur().end });
					d.bodyStarts.push_back(Cur().end);
					Next();
					PushScope(PrevEnd());
					ParseBlock();
					PopScope(Cur().start);
				}
				CloseBlock(block, T::End, "end");
			}

			void ParseWhile()
			{
				const int block = OpenBlock(Block::While, Cur());
				Next();
				ParseExpr();
				if (Is(T::Do))
				{
					SetHeaderEnd(block, Cur().end);
					Next();
				}
				else
					SyntaxError("Esperado 'do'");
				PushScope(PrevEnd());
				ParseBlock();
				PopScope(Cur().start);
				CloseBlock(block, T::End, "end");
			}

			void ParseDo()
			{
				const int block = OpenBlock(Block::Do, Cur());
				SetHeaderEnd(block, Cur().end);
				Next();
				PushScope(PrevEnd());
				ParseBlock();
				PopScope(Cur().start);
				CloseBlock(block, T::End, "end");
			}

			void ParseRepeat()
			{
				const int block = OpenBlock(Block::Repeat, Cur());
				SetHeaderEnd(block, Cur().end);
				Next();
				PushScope(PrevEnd());
				ParseBlock();
				if (Is(T::Until))
				{
					d.blocks[block].closeStart = Cur().start;
					d.blocks[block].closeEnd = Cur().end;
					Next();
					ParseExpr();
				}
				else
					CloseBlock(block, T::Until, "until");
				PopScope(Cur().start);
			}

			void ParseFor()
			{
				const int block = OpenBlock(Block::For, Cur());
				Next();
				std::vector<int> nameToks;
				if (Is(T::Name) || Is(T::Global))
				{
					d.tokens[p].type = T::Name;
					nameToks.push_back(p);
					Next();
				}
				else
					SyntaxError("Esperado nome");

				std::vector<std::string> types;
				if (Is(T::Assign))
				{
					Next();
					ParseExpr();
					Expect(T::Comma, ",");
					ParseExpr();
					if (Accept(T::Comma))
						ParseExpr();
					types.push_back("number");
				}
				else
				{
					while (Accept(T::Comma))
					{
						if (Is(T::Name) || Is(T::Global))
						{
							d.tokens[p].type = T::Name;
							nameToks.push_back(p);
							Next();
						}
						else
						{
							SyntaxError("Esperado nome");
							break;
						}
					}
					Expect(T::In, "in");
					std::vector<Ex> exprs = ParseExprList();
					if (!exprs.empty() && exprs[0].isCall && exprs[0].callee.kind == Callee::Api && exprs[0].callee.owner.empty() &&
						exprs[0].callee.name == "ipairs")
						types.push_back("number");
				}
				if (Is(T::Do))
				{
					SetHeaderEnd(block, Cur().end);
					Next();
				}
				else
					SyntaxError("Esperado 'do'");
				PushScope(PrevEnd());
				for (size_t i = 0; i < nameToks.size(); ++i)
				{
					const Token& t = d.tokens[nameToks[i]];
					Declare(TokText(nameToks[i]), Symbol::ForVar, t.start, t.end, PrevEnd(), i < types.size() ? types[i] : "", nameToks[i]);
				}
				ParseBlock();
				PopScope(Cur().start);
				CloseBlock(block, T::End, "end");
			}

			void ParseReturn()
			{
				Next();
				std::vector<Ex> list;
				if (!IsBlockEnd(Cur().type) && !Is(T::Semi))
					list = ParseExprList();
				Accept(T::Semi);
				const int f = funcStack.back();
				if (f >= 0 && !list.empty())
				{
					FuncInfo& fi = d.funcs[f];
					if (!fi.returnsSet)
					{
						for (size_t i = 0; i < list.size(); ++i)
							fi.returns.push_back(TypeForTarget(list, i));
						fi.returnsSet = true;
					}
				}
			}

			void ParseFunctionStat()
			{
				const int fTok = p;
				Next();
				if (!(Is(T::Name) || Is(T::Global)))
				{
					SyntaxError("Esperado nome");
					return;
				}
				d.tokens[p].type = T::Name;
				const int firstTok = p;
				const std::string firstName = TokText(p);
				Next();

				// caminho a.b.c[:d]
				std::vector<int> pathToks;
				bool colon = false;
				while (Is(T::Dot) || Is(T::Colon))
				{
					const bool isColon = Is(T::Colon);
					Next();
					if (!Is(T::Name))
					{
						SyntaxError("Esperado nome");
						break;
					}
					pathToks.push_back(p);
					Next();
					if (isColon)
					{
						colon = true;
						break;
					}
				}

				const int sym = FindSymbol(d, firstName, curScope, d.tokens[firstTok].start);
				if (pathToks.empty())
				{
					int fidx;
					if (sym >= 0)
					{
						d.symbols[sym].writes++;
						d.symbols[sym].refs.push_back(d.tokens[firstTok].start);
						d.nameRefs[firstTok].kind = NameRef::Local;
						d.nameRefs[firstTok].symbol = sym;
						fidx = ParseFuncBody(fTok, false, firstName, -1, d.tokens[firstTok].start, "");
						d.symbols[sym].funcIdx = fidx;
						d.symbols[sym].type = "function";
					}
					else
					{
						d.nameRefs[firstTok].kind = NameRef::Global;
						d.nameRefs[firstTok].member = firstName;
						d.nameRefs[firstTok].funcIdx = (int)d.funcs.size();
						docGlobalNames.insert(firstName);
						fidx = ParseFuncBody(fTok, false, firstName, -1, d.tokens[firstTok].start, "");
						GlobalDef g;
						g.name = firstName;
						g.type = "function";
						g.offset = d.tokens[firstTok].start;
						g.funcIdx = fidx;
						d.globals.push_back(g);
						d.nameRefs[firstTok].funcIdx = fidx;
					}
					return;
				}

				// metodo/campo: base e lida como referencia
				std::string baseType;
				int ownerSym = -1;
				if (sym >= 0)
				{
					Symbol& s = d.symbols[sym];
					s.reads++;
					s.refs.push_back(d.tokens[firstTok].start);
					d.nameRefs[firstTok].kind = NameRef::Local;
					d.nameRefs[firstTok].symbol = sym;
					baseType = s.type;
					ownerSym = ShapeIndex(d, baseType) >= 0 ? ShapeIndex(d, baseType) : (s.isTable || s.type.empty() || s.type == "table" ? sym : -1);
				}
				else
				{
					d.nameRefs[firstTok].kind = NameRef::Global;
					d.nameRefs[firstTok].member = firstName;
					if (!api.FindGlobal(firstName))
						globalUses.push_back({ firstTok, firstName });
					else
						d.nameRefs[firstTok].kind = NameRef::ApiGlobal;
				}

				const int lastTok = pathToks.back();
				const std::string fname = TokText(lastTok);
				for (size_t i = 0; i < pathToks.size(); ++i)
				{
					d.nameRefs[pathToks[i]].kind = NameRef::FieldDecl;
					d.memberNames.insert(TokText(pathToks[i]));
				}
				std::string ownerName = firstName;
				for (size_t i = 0; i + 1 < pathToks.size(); ++i)
					ownerName += "." + TokText(pathToks[i]);
				const int fidx = ParseFuncBody(fTok, colon, fname, pathToks.size() == 1 ? ownerSym : -1,
					d.tokens[lastTok].start, ownerName);
				d.nameRefs[lastTok].funcIdx = fidx;
				if (pathToks.size() == 1 && ownerSym >= 0)
				{
					Symbol& o = d.symbols[ownerSym];
					FieldInfo fi;
					fi.type = "function";
					fi.funcIdx = fidx;
					fi.declStart = d.tokens[lastTok].start;
					o.fields[fname] = fi;
					o.isTable = true;
				}
			}

			void ParseLocal()
			{
				const int localTok = p;
				(void)localTok;
				Next();
				if (Is(T::Function))
				{
					const int fTok = p;
					Next();
					if (!(Is(T::Name) || Is(T::Global)))
					{
						SyntaxError("Esperado nome");
						return;
					}
					d.tokens[p].type = T::Name;
					const int nameTok = p;
					const std::string name = TokText(nameTok);
					Next();
					const int s = Declare(name, Symbol::LocalFunction, d.tokens[nameTok].start, d.tokens[nameTok].end,
						d.tokens[nameTok].end, "function", nameTok);
					const int fidx = ParseFuncBody(fTok, false, name, -1, d.tokens[nameTok].start, "");
					d.symbols[s].funcIdx = fidx;
					return;
				}

				struct Pending { int tok; bool isConst; };
				std::vector<Pending> names;
				for (;;)
				{
					if (!(Is(T::Name) || Is(T::Global)))
					{
						SyntaxError("Esperado nome");
						break;
					}
					d.tokens[p].type = T::Name;
					Pending pend{ p, false };
					Next();
					if (Is(T::Lt))
					{
						Next();
						if (Is(T::Name))
						{
							const std::string attr = TokText(p);
							for (int i = d.tokens[p].start; i < d.tokens[p].end; ++i)
								d.styles[i] = (uint8_t)Style::Attribute;
							if (attr == "const" || attr == "close")
								pend.isConst = true;
							else
								AddDiag(Diagnostic::Error, d.tokens[p].start, d.tokens[p].end, "Atributo desconhecido '" + attr + "'");
							Next();
						}
						else
							SyntaxError("Esperado nome");
						Expect(T::Gt, ">");
					}
					names.push_back(pend);
					if (!Accept(T::Comma))
						break;
				}

				std::vector<Ex> exprs;
				if (Accept(T::Assign))
					exprs = ParseExprList();
				const int visible = PrevEnd();
				for (size_t i = 0; i < names.size(); ++i)
				{
					const Token& t = d.tokens[names[i].tok];
					const int exprIdx = (int)std::min(i, exprs.empty() ? (size_t)0 : exprs.size() - 1);
					std::string type = TypeForTarget(exprs, i);
					const bool hasInit = !exprs.empty();
					const bool initUnknown = hasInit && type.empty() && !(i < exprs.size() && exprs[i].type == "nil");
					const int s = Declare(TokText(names[i].tok), Symbol::Local, t.start, t.end, visible, type, names[i].tok);
					Symbol& sym = d.symbols[s];
					sym.isConst = names[i].isConst;
					if (initUnknown)
						sym.typeStable = false;
					if (!exprs.empty() && i < exprs.size())
					{
						const Ex& e = exprs[exprIdx];
						if (e.funcIdx >= 0)
						{
							sym.funcIdx = e.funcIdx;
							sym.type = "function";
						}
						if (e.isCtor)
						{
							sym.isTable = true;
							for (const auto& f : e.ctorFields)
								sym.fields[f.first] = f.second;
							sym.type = "table";
						}
						else if (e.type == "table")
							sym.isTable = true;
					}
				}
			}

			void ParseGlobalDecl()
			{
				Next(); // 'global'
				if (Is(T::Function))
				{
					const int fTok = p;
					Next();
					if (!Is(T::Name))
					{
						SyntaxError("Esperado nome");
						return;
					}
					const int nameTok = p;
					const std::string name = TokText(nameTok);
					Next();
					docGlobalNames.insert(name);
					d.nameRefs[nameTok].kind = NameRef::Global;
					d.nameRefs[nameTok].member = name;
					const int fidx = ParseFuncBody(fTok, false, name, -1, d.tokens[nameTok].start, "");
					d.nameRefs[nameTok].funcIdx = fidx;
					GlobalDef g;
					g.name = name;
					g.type = "function";
					g.offset = d.tokens[nameTok].start;
					g.funcIdx = fidx;
					d.globals.push_back(g);
					return;
				}
				if (Is(T::Lt))
				{
					Next();
					if (Is(T::Name))
					{
						for (int i = d.tokens[p].start; i < d.tokens[p].end; ++i)
							d.styles[i] = (uint8_t)Style::Attribute;
						Next();
					}
					Expect(T::Gt, ">");
				}
				if (Accept(T::Star))
					return;
				std::vector<int> toks;
				for (;;)
				{
					if (!Is(T::Name))
					{
						SyntaxError("Esperado nome");
						break;
					}
					toks.push_back(p);
					Next();
					if (Is(T::Lt))
					{
						Next();
						if (Is(T::Name))
						{
							for (int i = d.tokens[p].start; i < d.tokens[p].end; ++i)
								d.styles[i] = (uint8_t)Style::Attribute;
							Next();
						}
						Expect(T::Gt, ">");
					}
					if (!Accept(T::Comma))
						break;
				}
				std::vector<Ex> exprs;
				if (Accept(T::Assign))
					exprs = ParseExprList();
				for (size_t i = 0; i < toks.size(); ++i)
				{
					const std::string name = TokText(toks[i]);
					docGlobalNames.insert(name);
					d.nameRefs[toks[i]].kind = NameRef::Global;
					d.nameRefs[toks[i]].member = name;
					GlobalDef g;
					g.name = name;
					g.type = TypeForTarget(exprs, i);
					g.offset = d.tokens[toks[i]].start;
					g.funcIdx = i < exprs.size() ? exprs[i].funcIdx : -1;
					d.globals.push_back(g);
				}
			}

			void ApplyAssignment(const Ex& target, const Ex& value, const std::string& type, int tokIdx)
			{
				if (target.sym >= 0 && target.memberTok < 0 && !target.indexed && !target.isParenthesized)
				{
					Symbol& s = d.symbols[target.sym];
					if (s.reads > 0)
						s.reads--;
					s.writes++;
					if (s.isConst && s.kind != Symbol::Param)
						AddDiag(Diagnostic::Error, d.tokens[tokIdx].start, d.tokens[tokIdx].end,
							"Atribuição a uma variável constante '" + s.name + "'");
					if (value.funcIdx >= 0)
					{
						s.funcIdx = value.funcIdx;
						s.type = "function";
					}
					else if (type == "nil")
					{
					}
					else if (type.empty())
					{
						s.typeStable = false;
					}
					else if (s.type.empty() && s.typeStable)
						s.type = type;
					else if (s.type != type)
					{
						s.typeStable = false;
						s.type = "";
					}
					if (value.isCtor)
					{
						s.isTable = true;
						for (const auto& f : value.ctorFields)
							s.fields[f.first] = f.second;
						if (s.type.empty()) s.type = "table";
					}
					return;
				}
				if (target.memberTok >= 0 && !target.memberName.empty())
				{
					d.nameRefs[target.memberTok].kind = NameRef::FieldDecl;
					d.nameRefs[target.memberTok].funcIdx = value.funcIdx;
					int shape = -1;
					if (target.baseSym >= 0)
					{
						const Symbol& b = d.symbols[target.baseSym];
						shape = ShapeIndex(d, b.type);
						if (shape < 0 && (b.isTable || b.type == "table"))
							shape = target.baseSym;
					}
					if (shape >= 0)
					{
						FieldInfo fi;
						fi.type = value.funcIdx >= 0 ? "function" : (type == "nil" ? "" : type);
						fi.funcIdx = value.funcIdx;
						fi.declStart = d.tokens[target.memberTok].start;
						auto& fields = d.symbols[shape].fields;
						auto it = fields.find(target.memberName);
						if (it == fields.end() || it->second.type.empty())
							fields[target.memberName] = fi;
					}
					return;
				}
				if (!target.globalName.empty() && target.memberTok < 0 && !target.indexed)
				{
					docGlobalNames.insert(target.globalName);
					GlobalDef g;
					g.name = target.globalName;
					g.type = value.funcIdx >= 0 ? "function" : (type == "nil" ? "" : type);
					g.offset = d.tokens[tokIdx].start;
					g.funcIdx = value.funcIdx;
					d.globals.push_back(g);
				}
			}

			void ParseExprStat()
			{
				const int startTok = p;
				Ex first = ParseSuffixed();
				if (Is(T::Assign) || Is(T::Comma))
				{
					std::vector<Ex> targets;
					std::vector<int> targetToks;
					targets.push_back(first);
					targetToks.push_back(startTok);
					while (Accept(T::Comma))
					{
						targetToks.push_back(p);
						targets.push_back(ParseSuffixed());
					}
					if (!Expect(T::Assign, "="))
						return;
					std::vector<Ex> values = ParseExprList();
					for (size_t i = 0; i < targets.size(); ++i)
					{
						Ex empty;
						const Ex& v = i < values.size() ? values[i] : (values.empty() ? empty : values.back());
						ApplyAssignment(targets[i], (i < values.size() ? v : empty), TypeForTarget(values, i), targetToks[i]);
					}
					// Globais atribuidas deixam de ser 'indefinidas' (tratado em Finish via docGlobalNames)
					return;
				}
				if (!first.isCall)
					SyntaxError("Esperado '=' ou chamada de função");
			}

			// ---------------------------------------------------------- final
			void Finish()
			{
				// globais indefinidas
				if (api.warnUndefinedGlobals)
				{
					for (const GlobalUse& u : globalUses)
					{
						if (docGlobalNames.count(u.name))
							continue;
						AddDiag(Diagnostic::Warning, d.tokens[u.tok].start, d.tokens[u.tok].end,
							"Variável global indefinida: '" + u.name + "'");
					}
				}
				// membros inexistentes em tipos conhecidos
				for (const MemberUse& u : memberUses)
				{
					if (!u.symStable)
						continue;
					AddDiag(Diagnostic::Warning, d.tokens[u.tok].start, d.tokens[u.tok].end,
						"'" + u.name + "' não existe em '" + DisplayType(d, u.owner) + "'");
				}

				ApplyStyles();

				std::stable_sort(d.diagnostics.begin(), d.diagnostics.end(),
					[](const Diagnostic& a, const Diagnostic& b) { return a.start < b.start; });
				std::sort(d.bodyStarts.begin(), d.bodyStarts.end());
				for (const Block& b : d.blocks)
					if (!b.IsKeywordBlock())
						d.bodyStarts.push_back(b.openEnd);
				std::sort(d.bodyStarts.begin(), d.bodyStarts.end());
				d.bodyStarts.erase(std::unique(d.bodyStarts.begin(), d.bodyStarts.end()), d.bodyStarts.end());
			}

			bool FollowedByCall(int tok) const
			{
				if (tok + 1 >= (int)d.tokens.size())
					return false;
				const T t = d.tokens[tok + 1].type;
				return t == T::LParen || t == T::String || t == T::LBrace;
			}

			void PaintTok(int tok, Style st)
			{
				const Token& t = d.tokens[tok];
				for (int i = t.start; i < t.end && i < (int)d.styles.size(); ++i)
					d.styles[i] = (uint8_t)st;
			}

			void ApplyStyles()
			{
				for (int i = 0; i < (int)d.tokens.size(); ++i)
				{
					const Token& t = d.tokens[i];
					switch (t.type)
					{
					case T::Function: case T::Local: case T::Global:
					case T::And: case T::Or: case T::Not: case T::Nil: case T::True: case T::False:
						PaintTok(i, Style::Keyword);
						break;
					case T::Break: case T::Do: case T::Else: case T::Elseif: case T::End: case T::For: case T::Goto:
					case T::If: case T::In: case T::Repeat: case T::Return: case T::Then: case T::Until: case T::While:
						PaintTok(i, Style::ControlKeyword);
						break;
					case T::Name:
						PaintTok(i, StyleForName(i));
						break;
					default:
						break;
					}
				}
				// rotulos
				for (int i = 0; i < (int)d.tokens.size(); ++i)
					if (d.nameRefs[i].kind == NameRef::Label)
						PaintTok(i, Style::Label);
			}

			Style StyleForName(int i) const
			{
				const NameRef& r = d.nameRefs[i];
				const bool call = FollowedByCall(i);
				switch (r.kind)
				{
				case NameRef::Decl:
				case NameRef::Local:
				{
					const Symbol& s = d.symbols[r.symbol];
					if (s.isSelf)
						return Style::SelfVar;
					if (call || s.kind == Symbol::LocalFunction)
						return s.reads == 0 && s.kind == Symbol::LocalFunction ? Style::UnusedVariable : Style::Function;
					if (s.reads == 0 && s.name[0] != '_')
						return Style::UnusedVariable;
					return s.kind == Symbol::Param ? Style::Parameter : Style::Variable;
				}
				case NameRef::ApiGlobal:
				{
					const GlobalInfo* g = api.FindGlobal(r.member);
					if (g && g->isFunction)
						return Style::BuiltinFunction;
					if (g && api.FindType(g->type))
						return Style::Module;
					return call ? Style::BuiltinFunction : Style::Constant;
				}
				case NameRef::Global:
					if (r.funcIdx >= 0 || call)
						return Style::Function;
					for (const GlobalDef& g : d.globals)
						if (g.name == r.member && g.funcIdx >= 0)
							return Style::Function;
					return Style::Variable;
				case NameRef::Member:
				{
					const MemberRes mr = ResolveMember(r.owner, r.member);
					if (mr.api)
					{
						if (mr.api->kind == MemberKind::Function || mr.api->kind == MemberKind::Method)
							return Style::BuiltinFunction;
						if (mr.api->kind == MemberKind::Constant)
							return Style::Constant;
						return api.FindType(NormalizeApiType(mr.api->type)) ? Style::Module : Style::Property;
					}
					if (call || r.funcIdx >= 0 || mr.funcIdx >= 0)
						return Style::Function;
					return Style::Property;
				}
				case NameRef::FieldDecl:
					return (r.funcIdx >= 0 || call) ? Style::Function : Style::Property;
				case NameRef::Label:
					return Style::Label;
				default:
					return call ? Style::Function : Style::Variable;
				}
			}
		};
	}

	std::shared_ptr<Document> Analyze(const std::string& text, const ApiDatabase& api)
	{
		auto doc = std::make_shared<Document>();
		doc->text = text;
		doc->api = &api;
		doc->lineStarts.push_back(0);
		for (size_t i = 0; i < text.size(); ++i)
			if (text[i] == '\n')
				doc->lineStarts.push_back((int)i + 1);

		Analyzer analyzer(*doc, api);
		analyzer.Run();
		return doc;
	}
}
// ============================================================================
//  Parte 4: Servicos (completion, signature help, hover, definicao, ...)
// ============================================================================
namespace LuaSupport
{
	std::string DisplayType(const Document& doc, const std::string& type)
	{
		if (type.empty() || type == "any")
			return "any";
		if (type.compare(0, 5, "@sym:") == 0)
		{
			const int idx = std::atoi(type.c_str() + 5);
			if (idx >= 0 && idx < (int)doc.symbols.size())
				return doc.symbols[idx].name;
			return "table";
		}
		if (type == "stringlib")
			return "string";
		return type;
	}

	const std::vector<Snippet>& Snippets()
	{
		static const std::vector<Snippet> s = {
			{ "for", "for i = 1, n", "for ${1:i} = ${2:1}, ${3:10} do\n\t$0\nend", "Laço numérico." },
			{ "fori", "for i, v in ipairs", "for ${1:i}, ${2:v} in ipairs(${3:t}) do\n\t$0\nend", "Percorre uma lista (1..n)." },
			{ "forp", "for k, v in pairs", "for ${1:k}, ${2:v} in pairs(${3:t}) do\n\t$0\nend", "Percorre todos os pares de uma tabela." },
			{ "if", "if ... then", "if ${1:condicao} then\n\t$0\nend", "Condicional." },
			{ "ife", "if ... else", "if ${1:condicao} then\n\t$0\nelse\n\t\nend", "Condicional com else." },
			{ "ifei", "if ... elseif", "if ${1:condicao} then\n\t$0\nelseif ${2:outra} then\n\t\nelse\n\t\nend", "Condicional com elseif e else." },
			{ "while", "while ... do", "while ${1:condicao} do\n\t$0\nend", "Laço while." },
			{ "repeat", "repeat ... until", "repeat\n\t$0\nuntil ${1:condicao}", "Laço repeat-until." },
			{ "func", "function nome()", "function ${1:nome}(${2})\n\t$0\nend", "Declara uma função." },
			{ "lfunc", "local function nome()", "local function ${1:nome}(${2})\n\t$0\nend", "Declara uma função local." },
			{ "pcall", "pcall(function() ... end)", "local ok, err = pcall(function()\n\t$0\nend)\nif not ok then\n\tprint(err)\nend", "Chamada protegida com tratamento de erro." },
			{ "class", "tabela como classe", "local ${1:Classe} = {}\n${1:Classe}.__index = ${1:Classe}\n\nfunction ${1:Classe}.new()\n\tlocal self = setmetatable({}, ${1:Classe})\n\t$0\n\treturn self\nend", "Padrão de classe com metatable." },
		};
		return s;
	}

	int FuzzyScore(const std::string& pattern, const std::string& cand)
	{
		if (pattern.empty())
			return 0;
		if (pattern.size() > cand.size())
			return -1;
		auto low = [](char c) { return (char)((c >= 'A' && c <= 'Z') ? c + 32 : c); };
		// prefixo
		bool prefix = true;
		for (size_t i = 0; i < pattern.size(); ++i)
			if (low(pattern[i]) != low(cand[i])) { prefix = false; break; }
		if (prefix)
		{
			int score = 1000 - (int)(cand.size() - pattern.size());
			if (cand.compare(0, pattern.size(), pattern) == 0)
				score += 50;
			return score;
		}
		int score = 100;
		size_t pi = 0;
		int last = -2;
		for (size_t ci = 0; ci < cand.size() && pi < pattern.size(); ++ci)
		{
			if (low(cand[ci]) != low(pattern[pi]))
				continue;
			const bool boundary = ci == 0 || cand[ci - 1] == '_' || cand[ci - 1] == '.' ||
				(cand[ci - 1] >= 'a' && cand[ci - 1] <= 'z' && cand[ci] >= 'A' && cand[ci] <= 'Z');
			if (boundary) score += 25;
			if ((int)ci == last + 1) score += 15;
			else score -= std::min(10, (int)ci - last - 1);
			if (cand[ci] == pattern[pi]) score += 2;
			last = (int)ci;
			++pi;
		}
		if (pi < pattern.size())
			return -1;
		score -= (int)(cand.size() - pattern.size());
		return std::max(score, 1);
	}

	namespace
	{
		bool IsIdentChar(unsigned char c)
		{
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || (c >= '0' && c <= '9') || c >= 0x80;
		}

		std::string ParamLabel(const Param& p)
		{
			return p.name + (p.optional ? "?" : "") + ": " + (p.type.empty() ? "any" : p.type);
		}

		std::string FormatSignature(const std::string& prefix, const Member& m)
		{
			std::string s = prefix + m.name + "(";
			for (size_t i = 0; i < m.params.size(); ++i)
			{
				if (i) s += ", ";
				s += ParamLabel(m.params[i]);
			}
			if (m.vararg)
				s += m.params.empty() ? "..." : ", ...";
			s += ")";
			if (!m.returns.empty())
			{
				s += " -> ";
				for (size_t i = 0; i < m.returns.size(); ++i)
				{
					if (i) s += ", ";
					s += m.returns[i] == "@argfield" ? "Component" : m.returns[i];
				}
			}
			return s;
		}

		std::string FormatUserSignature(const FuncInfo& f, const std::string& name, bool skipSelf)
		{
			std::string s = name + "(";
			bool first = true;
			for (size_t i = 0; i < f.params.size(); ++i)
			{
				if (skipSelf && i == 0 && f.isMethod)
					continue;
				if (!first) s += ", ";
				first = false;
				s += f.params[i];
				if (i < f.paramTypes.size() && !f.paramTypes[i].empty())
					s += ": " + f.paramTypes[i];
			}
			if (f.vararg)
				s += first ? "..." : ", ...";
			s += ")";
			return s;
		}

		// ----------------------------------------------------- resolucao (livre)
		struct Res
		{
			std::string type;
			Callee callee;
			bool found = false;
		};

		int ShapeOf(const Document& d, const std::string& type)
		{
			if (type.compare(0, 5, "@sym:") != 0)
				return -1;
			const int idx = std::atoi(type.c_str() + 5);
			return idx >= 0 && idx < (int)d.symbols.size() ? idx : -1;
		}

		std::string NormType(const std::string& t)
		{
			return (t == "any" || t == "nil") ? std::string() : t;
		}

		Res SvcMember(const Document& d, const std::string& type, const std::string& name)
		{
			Res r;
			const int shape = ShapeOf(d, type);
			if (shape >= 0)
			{
				const auto& f = d.symbols[shape].fields;
				auto it = f.find(name);
				if (it != f.end())
				{
					r.found = true;
					r.type = it->second.type;
					if (it->second.funcIdx >= 0)
					{
						r.callee.kind = Callee::User;
						r.callee.funcIdx = it->second.funcIdx;
						r.callee.name = name;
						r.type = "function";
					}
				}
				return r;
			}
			if (type.empty() || !d.api)
				return r;
			const Member* m = d.api->FindMember(type, name);
			if (!m)
				return r;
			r.found = true;
			if (m->kind == MemberKind::Function || m->kind == MemberKind::Method)
			{
				r.type = "function";
				r.callee.kind = Callee::Api;
				r.callee.owner = type;
				r.callee.name = name;
			}
			else
				r.type = NormType(m->type);
			return r;
		}

		std::vector<std::string> SvcReturns(const Document& d, const Callee& c, const std::string& firstArgField)
		{
			std::vector<std::string> out;
			if (c.kind == Callee::User && c.funcIdx >= 0 && c.funcIdx < (int)d.funcs.size())
				return d.funcs[c.funcIdx].returns;
			if (c.kind != Callee::Api || !d.api)
				return out;
			const Member* m = nullptr;
			if (c.owner.empty())
			{
				const GlobalInfo* g = d.api->FindGlobal(c.name);
				if (g && g->isFunction)
					m = &g->fn;
			}
			else
				m = d.api->FindMember(c.owner, c.name);
			if (!m)
				return out;
			for (const std::string& r : m->returns)
			{
				if (r == "@argfield")
					out.push_back(!firstArgField.empty() && d.api->FindType(firstArgField) ? firstArgField : std::string());
				else
					out.push_back(NormType(r));
			}
			return out;
		}

		const Member* SvcApiMember(const Document& d, const Callee& c)
		{
			if (c.kind != Callee::Api || !d.api)
				return nullptr;
			if (c.owner.empty())
			{
				const GlobalInfo* g = d.api->FindGlobal(c.name);
				return (g && g->isFunction) ? &g->fn : nullptr;
			}
			return d.api->FindMember(c.owner, c.name);
		}

		// Avalia o tipo da expressao em cadeia que termina no token 'endTok'.
		std::string ChainType(const Document& d, int endTok, int scope, int offset, Callee* calleeOut = nullptr)
		{
			struct Elem { enum K { Name, Dot, Colon, Call, Index, Str, Table, Paren } k; std::string name; std::string hint; std::string argField; };
			std::vector<Elem> elems;
			int i = endTok;
			auto isElemEnd = [&](int idx)
			{
				if (idx < 0) return false;
				const T t = d.tokens[idx].type;
				return t == T::Name || t == T::RParen || t == T::RBracket || t == T::String || t == T::RBrace;
			};
			while (i >= 0)
			{
				const Token& t = d.tokens[i];
				if (t.type == T::Name)
				{
					Elem e;
					e.name = d.text.substr(t.start, t.end - t.start);
					const int prev = i - 1;
					if (prev >= 0 && (d.tokens[prev].type == T::Dot || d.tokens[prev].type == T::Colon))
					{
						e.k = d.tokens[prev].type == T::Dot ? Elem::Dot : Elem::Colon;
						elems.push_back(e);
						i = prev - 1;
						if (!isElemEnd(i)) return "";
						continue;
					}
					e.k = Elem::Name;
					elems.push_back(e);
					break;
				}
				if (t.type == T::RParen || t.type == T::RBracket)
				{
					const T open = t.type == T::RParen ? T::LParen : T::LBracket;
					int depth = 0, j = i;
					for (; j >= 0; --j)
					{
						if (d.tokens[j].type == t.type) ++depth;
						else if (d.tokens[j].type == open && --depth == 0) break;
					}
					if (j < 0)
						return "";
					if (t.type == T::RParen && !isElemEnd(j - 1))
					{
						Elem e;
						e.k = Elem::Paren;
						if (i - j == 2)
						{
							const T it = d.tokens[j + 1].type;
							e.hint = it == T::String ? "string" : it == T::Number ? "number" : "";
						}
						elems.push_back(e);
						break;
					}
					Elem e;
					e.k = t.type == T::RParen ? Elem::Call : Elem::Index;
					if (e.k == Elem::Call)
					{
						for (int q = j + 1; q + 2 < i; ++q)
						{
							if (d.tokens[q].type == T::Name && d.tokens[q + 1].type == T::Dot && d.tokens[q + 2].type == T::Name)
							{
								e.argField = d.text.substr(d.tokens[q + 2].start, d.tokens[q + 2].end - d.tokens[q + 2].start);
								break;
							}
							if (d.tokens[q].type == T::Comma)
								break;
						}
					}
					elems.push_back(e);
					i = j - 1;
					continue;
				}
				if (t.type == T::String) { Elem e; e.k = Elem::Str; elems.push_back(e); break; }
				if (t.type == T::RBrace) { Elem e; e.k = Elem::Table; elems.push_back(e); break; }
				return "";
			}

			std::string type;
			Callee callee;
			for (int k = (int)elems.size() - 1; k >= 0; --k)
			{
				const Elem& e = elems[k];
				switch (e.k)
				{
				case Elem::Name:
				{
					const int sym = FindSymbol(d, e.name, scope, offset);
					callee = Callee();
					if (sym >= 0)
					{
						const Symbol& s = d.symbols[sym];
						type = (s.isTable && (s.type.empty() || s.type == "table")) ? "@sym:" + std::to_string(sym) : s.type;
						if (s.funcIdx >= 0)
						{
							callee.kind = Callee::User;
							callee.funcIdx = s.funcIdx;
							callee.name = e.name;
						}
					}
					else if (const GlobalInfo* g = d.api ? d.api->FindGlobal(e.name) : nullptr)
					{
						if (g->isFunction)
						{
							type = "function";
							callee.kind = Callee::Api;
							callee.name = e.name;
						}
						else
							type = NormType(g->type);
					}
					else
					{
						type = "";
						for (int gi = (int)d.globals.size() - 1; gi >= 0; --gi)
							if (d.globals[gi].name == e.name)
							{
								type = d.globals[gi].type;
								if (d.globals[gi].funcIdx >= 0)
								{
									callee.kind = Callee::User;
									callee.funcIdx = d.globals[gi].funcIdx;
									callee.name = e.name;
								}
								break;
							}
					}
					break;
				}
				case Elem::Dot:
				case Elem::Colon:
				{
					const Res r = SvcMember(d, type, e.name);
					type = r.type;
					callee = r.callee;
					break;
				}
				case Elem::Call:
				{
					const auto rets = SvcReturns(d, callee, e.argField);
					type = rets.empty() ? "" : rets[0];
					callee = Callee();
					break;
				}
				case Elem::Index: type = ""; callee = Callee(); break;
				case Elem::Str: type = "string"; break;
				case Elem::Table: type = "table"; break;
				case Elem::Paren: type = e.hint; break;
				}
			}
			if (calleeOut)
				*calleeOut = callee;
			return type;
		}

		const CallInfo* InnermostCall(const Document& d, int cursor)
		{
			const CallInfo* best = nullptr;
			for (const CallInfo& c : d.calls)
			{
				const int endLimit = c.close >= 0 ? c.close : c.end;
				if (c.open < cursor && cursor <= endLimit)
					if (!best || c.open > best->open)
						best = &c;
			}
			return best;
		}

		int ArgIndex(const CallInfo& c, int cursor)
		{
			int idx = 0;
			for (int comma : c.commas)
				if (comma < cursor)
					++idx;
			return idx;
		}

		bool IsAncestorScope(const Document& d, int ancestor, int scope)
		{
			for (int s = scope; s >= 0; s = d.scopes[s].parent)
				if (s == ancestor)
					return true;
			return false;
		}
	}

	// ------------------------------------------------------------------------
	//  Autocomplete
	// ------------------------------------------------------------------------
	CompletionResult Complete(const Document& d, int cursor, bool manual)
	{
		CompletionResult res;
		const int n = (int)d.text.size();
		cursor = std::max(0, std::min(cursor, n));
		res.replaceStart = res.replaceEnd = cursor;
		if (!d.api)
			return res;
		const ApiDatabase& api = d.api ? *d.api : ApiDatabase::Global();

		// dentro de comentario?
		if (cursor > 0)
		{
			const Style st = (Style)d.styles[cursor - 1];
			if (st == Style::Comment || st == Style::DocComment || st == Style::DocTag || st == Style::DocType)
				return res;
		}

		auto add = [&](std::vector<CompletionEntry>& out, CompletionEntry&& e, const std::string& prefix, int bonus)
		{
			const int s = FuzzyScore(prefix, e.text);
			if (s < 0)
				return;
			e.score = s + bonus;
			out.push_back(std::move(e));
		};

		// ---- dentro de string: sugere valores do parametro
		{
			const int tk = d.TokenAt(cursor > 0 ? cursor - 1 : 0);
			if (tk >= 0 && d.tokens[tk].type == T::String && cursor > d.tokens[tk].start && d.text[d.tokens[tk].start] != '[')
			{
				const Token& st = d.tokens[tk];
				const bool closed = st.end - st.start >= 2 && d.text[st.end - 1] == d.text[st.start];
				if (cursor < (closed ? st.end : st.end + 1))
				{
					res.inString = true;
					res.replaceStart = st.start + 1;
					res.replaceEnd = cursor;
					const std::string typed = d.text.substr(st.start + 1, std::max(0, cursor - st.start - 1));
					const CallInfo* ci = InnermostCall(d, cursor);
					if (ci)
					{
						const Member* m = SvcApiMember(d, ci->callee);
						const int ai = ArgIndex(*ci, cursor);
						if (m && ai < (int)m->params.size() && m->params[ai].quoted)
							for (const std::string& v : m->params[ai].values)
							{
								CompletionEntry e;
								e.text = v;
								e.detail = m->params[ai].name + ": " + m->params[ai].type;
								e.doc = m->params[ai].doc;
								e.kind = CompletionKind::Value;
								add(res.items, std::move(e), typed, 0);
							}
					}
					std::sort(res.items.begin(), res.items.end(), [](const CompletionEntry& a, const CompletionEntry& b)
						{ return a.score != b.score ? a.score > b.score : a.text < b.text; });
					return res;
				}
			}
			else if (tk >= 0 && d.tokens[tk].type == T::String && cursor > d.tokens[tk].start)
				return res;
		}

		// ---- prefixo
		int prefixStart = cursor;
		while (prefixStart > 0 && IsIdentChar((unsigned char)d.text[prefixStart - 1]))
			--prefixStart;
		const std::string prefix = d.text.substr(prefixStart, cursor - prefixStart);
		if (!prefix.empty() && prefix[0] >= '0' && prefix[0] <= '9')
			return res;
		res.replaceStart = prefixStart;
		res.replaceEnd = cursor;

		const int prevTok = d.TokenBefore(prefixStart);
		const T prevType = prevTok >= 0 ? d.tokens[prevTok].type : T::Eof;
		const int scope = d.ScopeAt(cursor);

		// ---- acesso a membro
		if (prevType == T::Dot || prevType == T::Colon)
		{
			// '::' e '..' sao tokens proprios, entao aqui e realmente membro
			const bool colon = prevType == T::Colon;
			res.memberAccess = true;
			const std::string type = prevTok > 0 ? ChainType(d, prevTok - 1, scope, cursor) : std::string();
			const int shape = ShapeOf(d, type);
			if (shape >= 0)
			{
				for (const auto& f : d.symbols[shape].fields)
				{
					const bool fn = f.second.funcIdx >= 0;
					if (colon && !fn)
						continue;
					CompletionEntry e;
					e.text = f.first;
					e.kind = fn ? CompletionKind::Method : CompletionKind::Property;
					if (fn)
					{
						const FuncInfo& fi = d.funcs[f.second.funcIdx];
						e.detail = FormatUserSignature(fi, f.first, colon);
						e.doc = fi.doc;
					}
					else
						e.detail = DisplayType(d, f.second.type);
					add(res.items, std::move(e), prefix, 0);
				}
			}
			else if (!type.empty())
			{
				std::vector<const Member*> members;
				api.CollectMembers(type, members);
				for (const Member* m : members)
				{
					const bool isFn = m->kind == MemberKind::Function || m->kind == MemberKind::Method;
					if (colon && m->kind != MemberKind::Method)
						continue;
					CompletionEntry e;
					e.text = m->name;
					e.doc = m->doc;
					if (isFn)
					{
						e.kind = m->kind == MemberKind::Method ? CompletionKind::Method : CompletionKind::Function;
						e.detail = FormatSignature("", *m);
					}
					else
					{
						e.kind = m->kind == MemberKind::Constant ? CompletionKind::Constant : CompletionKind::Property;
						e.detail = m->type;
					}
					// metodo acessado com '.' fica em segundo plano
					add(res.items, std::move(e), prefix, (!colon && m->kind == MemberKind::Method) ? -50 : 0);
				}
			}
			else
			{
				for (const std::string& w : d.memberNames)
				{
					CompletionEntry e;
					e.text = w;
					e.kind = CompletionKind::Word;
					e.detail = "campo";
					add(res.items, std::move(e), prefix, -20);
				}
			}
			std::sort(res.items.begin(), res.items.end(), [](const CompletionEntry& a, const CompletionEntry& b)
				{ return a.score != b.score ? a.score > b.score : a.text < b.text; });
			if (res.items.size() > 150) res.items.resize(150);
			return res;
		}

		// ---- contexto de declaracao: nomeando algo novo
		if (prevType == T::Local || prevType == T::Function || prevType == T::Goto || prevType == T::DColon)
		{
			if (prevType == T::Local && !prefix.empty() && FuzzyScore(prefix, "function") >= 0)
			{
				CompletionEntry e;
				e.text = "function";
				e.kind = CompletionKind::Keyword;
				e.detail = "keyword";
				add(res.items, std::move(e), prefix, 0);
			}
			return res;
		}
		if (prefix.empty() && !manual)
		{
			// sem prefixo: so mostra se o parametro atual tem valores esperados
			bool expects = false;
			if (const CallInfo* ci0 = InnermostCall(d, cursor))
			{
				const Member* m0 = SvcApiMember(d, ci0->callee);
				const int ai0 = ArgIndex(*ci0, cursor);
				expects = m0 && ai0 < (int)m0->params.size() && !m0->params[ai0].values.empty();
			}
			if (!expects)
				return res;
		}

		// ---- identificadores
		std::unordered_set<std::string> seen;

		// valores esperados pelo parametro atual
		if (const CallInfo* ci = InnermostCall(d, cursor))
		{
			const Member* m = SvcApiMember(d, ci->callee);
			const int ai = ArgIndex(*ci, cursor);
			if (m && ai < (int)m->params.size() && !m->params[ai].values.empty())
			{
				const Param& pr = m->params[ai];
				for (const std::string& v : pr.values)
				{
					CompletionEntry e;
					e.text = pr.quoted ? "\"" + v + "\"" : v;
					e.insertText = e.text;
					e.detail = pr.name + ": " + pr.type;
					e.doc = pr.doc;
					e.kind = CompletionKind::Value;
					const int before = (int)res.items.size();
					add(res.items, std::move(e), pr.quoted ? (prefix.empty() ? prefix : prefix) : prefix, 400);
					if ((int)res.items.size() > before)
						seen.insert(res.items.back().text);
				}
			}
		}

		// locais visiveis
		for (int i = (int)d.symbols.size() - 1; i >= 0; --i)
		{
			const Symbol& s = d.symbols[i];
			if (s.visibleFrom > cursor || !IsAncestorScope(d, s.scope, scope) || s.name.empty())
				continue;
			if (!seen.insert(s.name).second)
				continue;
			CompletionEntry e;
			e.text = s.name;
			if (s.funcIdx >= 0)
			{
				e.kind = CompletionKind::Function;
				e.detail = FormatUserSignature(d.funcs[s.funcIdx], s.name, false);
				e.doc = d.funcs[s.funcIdx].doc;
			}
			else
			{
				e.kind = s.kind == Symbol::Param ? CompletionKind::Parameter : CompletionKind::Variable;
				e.detail = DisplayType(d, s.type);
			}
			add(res.items, std::move(e), prefix, 60);
		}
		// globais do arquivo
		for (const GlobalDef& g : d.globals)
		{
			if (!seen.insert(g.name).second)
				continue;
			CompletionEntry e;
			e.text = g.name;
			if (g.funcIdx >= 0)
			{
				e.kind = CompletionKind::Function;
				e.detail = FormatUserSignature(d.funcs[g.funcIdx], g.name, false);
				e.doc = d.funcs[g.funcIdx].doc;
			}
			else
			{
				e.kind = CompletionKind::Variable;
				e.detail = DisplayType(d, g.type);
			}
			add(res.items, std::move(e), prefix, 40);
		}
		// API (stdlib + engine)
		for (const GlobalInfo& g : api.Globals())
		{
			if (!seen.insert(g.name).second)
				continue;
			CompletionEntry e;
			e.text = g.name;
			e.doc = g.doc;
			if (g.isFunction)
			{
				e.kind = CompletionKind::Function;
				e.detail = FormatSignature("", g.fn);
			}
			else if (api.FindType(g.type))
			{
				e.kind = CompletionKind::Module;
				e.detail = "módulo";
			}
			else
			{
				e.kind = CompletionKind::Constant;
				e.detail = g.type;
			}
			add(res.items, std::move(e), prefix, 20);
		}
		// callbacks da engine
		for (const CallbackInfo& cb : api.Callbacks())
		{
			bool defined = false;
			for (const GlobalDef& g : d.globals)
				if (g.name == cb.name) { defined = true; break; }
			if (defined)
				continue;
			std::string args;
			for (size_t i = 0; i < cb.params.size(); ++i)
				args += (i ? ", " : "") + cb.params[i].name;
			CompletionEntry e;
			e.text = cb.name;
			e.insertText = "function " + cb.name + "(" + args + ")\n\t$0\nend";
			e.snippet = true;
			e.kind = CompletionKind::Callback;
			e.detail = "callback da engine";
			e.doc = cb.doc;
			add(res.items, std::move(e), prefix, 70);
		}
		// palavras-chave
		static const char* const keywords[] = { "and", "break", "do", "else", "elseif", "end", "false", "for", "function",
			"goto", "if", "in", "local", "nil", "not", "or", "repeat", "return", "then", "true", "until", "while" };
		for (const char* k : keywords)
		{
			if (!seen.insert(k).second)
				continue;
			CompletionEntry e;
			e.text = k;
			e.kind = CompletionKind::Keyword;
			e.detail = "keyword";
			add(res.items, std::move(e), prefix, 0);
		}
		// snippets
		for (const Snippet& sn : Snippets())
		{
			CompletionEntry e;
			e.text = sn.prefix;
			e.insertText = sn.body;
			e.snippet = true;
			e.kind = CompletionKind::Snippet;
			e.detail = sn.label;
			e.doc = sn.doc;
			if (seen.count(e.text))
				e.text += " ";
			add(res.items, std::move(e), prefix, -5);
		}
		// palavras do documento
		if (prefix.size() >= 2)
		{
			for (int i = 0; i < (int)d.tokens.size(); ++i)
			{
				if (d.tokens[i].type != T::Name || (d.tokens[i].start <= cursor && cursor <= d.tokens[i].end))
					continue;
				const std::string w = d.text.substr(d.tokens[i].start, d.tokens[i].end - d.tokens[i].start);
				if (!seen.insert(w).second)
					continue;
				CompletionEntry e;
				e.text = w;
				e.kind = CompletionKind::Word;
				e.detail = "palavra";
				add(res.items, std::move(e), prefix, -30);
			}
		}

		std::sort(res.items.begin(), res.items.end(), [](const CompletionEntry& a, const CompletionEntry& b)
			{
				if (a.score != b.score) return a.score > b.score;
				return a.text < b.text;
			});
		if (res.items.size() > 120)
			res.items.resize(120);
		return res;
	}

	// ------------------------------------------------------------------------
	//  Signature help
	// ------------------------------------------------------------------------
	bool GetSignatureHelp(const Document& d, int cursor, SignatureHelp& out)
	{
		const CallInfo* ci = InnermostCall(d, cursor);
		if (!ci || ci->callee.kind == Callee::None)
			return false;
		out = SignatureHelp();
		out.colon = ci->callee.colon;
		out.activeParam = ArgIndex(*ci, cursor);
		if (ci->callee.kind == Callee::Api)
		{
			const Member* m = SvcApiMember(d, ci->callee);
			if (!m)
				return false;
			out.name = (ci->callee.owner.empty() || m->kind == MemberKind::Method ? "" : ci->callee.owner + ".") + m->name;
			for (const Param& p : m->params)
				out.paramLabels.push_back(ParamLabel(p));
			if (m->vararg)
				out.paramLabels.push_back("...");
			out.returns = m->returns;
			out.vararg = m->vararg;
			out.doc = m->doc;
			if (out.activeParam < (int)m->params.size())
				out.paramDoc = m->params[out.activeParam].doc;
			if (out.activeParam >= (int)out.paramLabels.size() && m->vararg)
				out.activeParam = (int)out.paramLabels.size() - 1;
			return true;
		}
		if (ci->callee.funcIdx < 0 || ci->callee.funcIdx >= (int)d.funcs.size())
			return false;
		const FuncInfo& f = d.funcs[ci->callee.funcIdx];
		out.name = f.name.empty() ? ci->callee.name : f.name;
		for (size_t i = 0; i < f.params.size(); ++i)
		{
			if (i == 0 && f.isMethod && ci->callee.colon)
				continue;
			out.paramLabels.push_back(f.params[i] + (i < f.paramTypes.size() && !f.paramTypes[i].empty() ? ": " + f.paramTypes[i] : ""));
		}
		if (f.vararg)
			out.paramLabels.push_back("...");
		out.returns = f.returns;
		out.doc = f.doc;
		if (out.activeParam >= (int)out.paramLabels.size() && f.vararg)
			out.activeParam = (int)out.paramLabels.size() - 1;
		return true;
	}

	// ------------------------------------------------------------------------
	//  Hover
	// ------------------------------------------------------------------------
	bool GetHover(const Document& d, int offset, HoverInfo& out)
	{
		const int tk = d.TokenAt(offset);
		if (tk < 0 || d.tokens[tk].type != T::Name || !d.api)
			return false;
		const NameRef& r = d.nameRefs[tk];
		out = HoverInfo();
		out.start = d.tokens[tk].start;
		out.end = d.tokens[tk].end;
		const std::string name = d.text.substr(out.start, out.end - out.start);

		switch (r.kind)
		{
		case NameRef::Local:
		case NameRef::Decl:
		{
			const Symbol& s = d.symbols[r.symbol];
			if (s.funcIdx >= 0)
			{
				out.signature = std::string(s.kind == Symbol::LocalFunction ? "local function " : "(local) ") +
					FormatUserSignature(d.funcs[s.funcIdx], name, false);
				out.doc = d.funcs[s.funcIdx].doc;
			}
			else
			{
				const char* kind = s.kind == Symbol::Param ? "(parâmetro) " : s.kind == Symbol::ForVar ? "(variável de laço) " : "(local) ";
				out.signature = std::string(kind) + name + ": " + DisplayType(d, s.type);
				if (s.isConst) out.signature = "<const> " + out.signature;
			}
			return true;
		}
		case NameRef::ApiGlobal:
		{
			const GlobalInfo* g = d.api->FindGlobal(r.member);
			if (!g)
				return false;
			if (g->isFunction)
				out.signature = "(função) " + FormatSignature("", g->fn);
			else if (d.api->FindType(g->type))
				out.signature = "(módulo) " + g->name;
			else
				out.signature = "(global) " + g->name + ": " + DisplayType(d, g->type);
			out.doc = g->doc.empty() && d.api->FindType(g->type) ? d.api->FindType(g->type)->doc : g->doc;
			return true;
		}
		case NameRef::Global:
		case NameRef::FieldDecl:
		{
			if (r.funcIdx >= 0 && r.funcIdx < (int)d.funcs.size())
			{
				out.signature = "(função) " + FormatUserSignature(d.funcs[r.funcIdx], name, false);
				out.doc = d.funcs[r.funcIdx].doc;
				return true;
			}
			if (r.kind == NameRef::Global)
			{
				for (const GlobalDef& g : d.globals)
					if (g.name == name)
					{
						if (g.funcIdx >= 0)
						{
							out.signature = "(função) " + FormatUserSignature(d.funcs[g.funcIdx], name, false);
							out.doc = d.funcs[g.funcIdx].doc;
						}
						else
							out.signature = "(global) " + name + ": " + DisplayType(d, g.type);
						return true;
					}
				out.signature = "(global indefinida) " + name;
				return true;
			}
			out.signature = "(campo) " + name;
			return true;
		}
		case NameRef::Member:
		{
			const std::string owner = r.owner;
			const int shape = ShapeOf(d, owner);
			if (shape >= 0)
			{
				auto it = d.symbols[shape].fields.find(r.member);
				if (it == d.symbols[shape].fields.end())
					return false;
				if (it->second.funcIdx >= 0)
				{
					const FuncInfo& f = d.funcs[it->second.funcIdx];
					out.signature = "(método) " + FormatUserSignature(f, d.symbols[shape].name + (f.isMethod ? ":" : ".") + r.member, f.isMethod);
					out.doc = f.doc;
				}
				else
					out.signature = "(campo) " + d.symbols[shape].name + "." + r.member + ": " + DisplayType(d, it->second.type);
				return true;
			}
			const Member* m = owner.empty() ? nullptr : d.api->FindMember(owner, r.member);
			if (!m)
				return false;
			const std::string ownerName = DisplayType(d, owner);
			if (m->kind == MemberKind::Method)
				out.signature = "(método) " + FormatSignature(ownerName + ":", *m);
			else if (m->kind == MemberKind::Function)
				out.signature = "(função) " + FormatSignature(ownerName + ".", *m);
			else
				out.signature = std::string(m->kind == MemberKind::Constant ? "(constante) " : "(campo) ") + ownerName + "." + m->name + ": " + (m->type.empty() ? "any" : m->type);
			out.doc = m->doc;
			return true;
		}
		default:
			return false;
		}
	}

	// ------------------------------------------------------------------------
	//  Definicao / referencias
	// ------------------------------------------------------------------------
	bool GetDefinition(const Document& d, int offset, int& targetStart, int& targetEnd)
	{
		const int tk = d.TokenAt(offset);
		if (tk < 0 || d.tokens[tk].type != T::Name)
			return false;
		const NameRef& r = d.nameRefs[tk];
		const int len = d.tokens[tk].end - d.tokens[tk].start;
		switch (r.kind)
		{
		case NameRef::Local:
		case NameRef::Decl:
		{
			const Symbol& s = d.symbols[r.symbol];
			if (s.declStart < 0)
				return false;
			targetStart = s.declStart;
			targetEnd = s.declEnd;
			return targetStart != d.tokens[tk].start;
		}
		case NameRef::Global:
		{
			const std::string name = d.text.substr(d.tokens[tk].start, len);
			for (const GlobalDef& g : d.globals)
				if (g.name == name)
				{
					targetStart = g.offset;
					targetEnd = g.offset + (int)name.size();
					return targetStart != d.tokens[tk].start;
				}
			return false;
		}
		case NameRef::Member:
		{
			const int shape = ShapeOf(d, r.owner);
			if (shape < 0)
				return false;
			auto it = d.symbols[shape].fields.find(r.member);
			if (it == d.symbols[shape].fields.end() || it->second.declStart < 0)
				return false;
			targetStart = it->second.declStart;
			targetEnd = targetStart + (int)r.member.size();
			return targetStart != d.tokens[tk].start;
		}
		default:
			return false;
		}
	}

	std::vector<std::pair<int, int>> FindReferences(const Document& d, int offset, std::string* nameOut)
	{
		std::vector<std::pair<int, int>> out;
		const int tk = d.TokenAt(offset);
		if (tk < 0 || d.tokens[tk].type != T::Name)
			return out;
		const NameRef& r = d.nameRefs[tk];
		const std::string name = d.text.substr(d.tokens[tk].start, d.tokens[tk].end - d.tokens[tk].start);
		if (nameOut)
			*nameOut = name;
		if (r.kind == NameRef::Local || r.kind == NameRef::Decl)
		{
			const Symbol& s = d.symbols[r.symbol];
			if (s.isSelf && s.declStart < 0)
				return out;
			if (s.declStart >= 0)
				out.push_back({ s.declStart, s.declEnd });
			for (int ref : s.refs)
				out.push_back({ ref, ref + (int)name.size() });
		}
		else if (r.kind == NameRef::Global)
		{
			for (int i = 0; i < (int)d.tokens.size(); ++i)
				if (d.tokens[i].type == T::Name && d.nameRefs[i].kind == NameRef::Global && d.nameRefs[i].member == name)
					out.push_back({ d.tokens[i].start, d.tokens[i].end });
		}
		std::sort(out.begin(), out.end());
		out.erase(std::unique(out.begin(), out.end()), out.end());
		return out;
	}

	// ------------------------------------------------------------------------
	//  Indentacao
	// ------------------------------------------------------------------------
	std::vector<int> ComputeIndentation(const Document& d)
	{
		const int lines = d.LineCount();
		std::vector<int> level(lines, 0);
		std::unordered_map<int, int> openAt, closeAt;
		std::unordered_set<int> middleAt;
		for (int i = 0; i < (int)d.blocks.size(); ++i)
		{
			const Block& b = d.blocks[i];
			openAt[b.openStart] = i;
			if (b.closeStart >= 0)
				closeAt[b.closeStart] = i;
			for (const auto& m : b.middles)
				middleAt.insert(m.first);
		}

		std::vector<int> stack; // linha em que cada bloco aberto comecou
		size_t ti = 0;
		for (int line = 0; line < lines; ++line)
		{
			const int lineStart = d.lineStarts[line];
			const int lineEnd = line + 1 < lines ? d.lineStarts[line + 1] - 1 : (int)d.text.size();
			int first = lineStart;
			while (first < lineEnd && (d.text[first] == ' ' || d.text[first] == '\t' || d.text[first] == '\r'))
				++first;
			if (first >= lineEnd)
			{
				level[line] = 0;
				// ainda precisa consumir tokens (nenhum nesta linha)
				continue;
			}
			// continuacao de string/comentario longo?
			const Style st = (Style)d.styles[first];
			bool inside = false;
			if (st == Style::String)
			{
				const int tk = d.TokenAt(first);
				inside = tk >= 0 && d.tokens[tk].start < lineStart;
			}
			else if ((st == Style::Comment || st == Style::DocComment) && !(first + 1 < lineEnd && d.text[first] == '-' && d.text[first + 1] == '-'))
				inside = true;
			else if (st == Style::Comment || st == Style::DocComment)
			{
				// "--" no inicio mas dentro de comentario longo aberto antes?
				// um comentario de linha comeca exatamente em 'first'; se o byte anterior tambem e comentario, esta dentro de um longo
				if (first > 0 && (Style)d.styles[first - 1] == st && lineStart > 0 && d.text[lineStart - 1] == '\n' &&
					(Style)d.styles[lineStart - 1 > 0 ? lineStart - 1 : 0] == st && first == lineStart)
					inside = true;
			}

			// tokens desta linha
			const size_t firstTok = ti;
			while (ti < d.tokens.size() && d.tokens[ti].type != T::Eof && d.tokens[ti].start < lineEnd + 1 && d.tokens[ti].start < (line + 1 < lines ? d.lineStarts[line + 1] : (int)d.text.size() + 1))
				++ti;
			// tokens multi-linha podem pular linhas: 'ti' segue o inicio do token

			if (inside)
			{
				level[line] = -1;
			}
			else
			{
				std::vector<int> temp = stack;
				for (size_t k = firstTok; k < ti; ++k)
				{
					const int s = d.tokens[k].start;
					if (closeAt.count(s))
					{
						if (!temp.empty()) temp.pop_back();
					}
					else if (middleAt.count(s))
					{
						if (!temp.empty()) temp.pop_back();
					}
					else
						break;
				}
				int lvl = 0, lastLine = -1;
				for (int l : temp)
				{
					if (l != lastLine)
						++lvl;
					lastLine = l;
				}
				level[line] = lvl;
			}

			for (size_t k = firstTok; k < ti; ++k)
			{
				const int s = d.tokens[k].start;
				if (closeAt.count(s))
				{
					if (!stack.empty()) stack.pop_back();
				}
				else if (openAt.count(s))
					stack.push_back(line);
			}
		}
		return level;
	}

	int FindBlockForCloser(const Document& d, int offset)
	{
		for (int i = 0; i < (int)d.blocks.size(); ++i)
		{
			const Block& b = d.blocks[i];
			if (b.closeStart == offset)
				return i;
			for (const auto& m : b.middles)
				if (m.first == offset)
					return i;
		}
		return -1;
	}
}
