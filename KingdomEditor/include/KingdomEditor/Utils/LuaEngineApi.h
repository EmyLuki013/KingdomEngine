// ============================================================================
//  LuaEngineApi.h
//  Descreve para o editor a API Lua exposta pelo ScriptComponent
//  (veja doc/lua-api.md e KingdomEngine/src/Scene/ScriptComponent.cpp).
//
//  >>> Ao adicionar funcoes novas no ScriptComponent, registre-as aqui para
//  >>> ganhar autocomplete, hover, signature help e checagem de argumentos.
// ============================================================================
#pragma once

#include <ImGui/LuaSupport.h>

namespace Editor
{
	inline void RegisterKingdomLuaApi(LuaSupport::ApiDatabase& db)
	{
		// ------------------------------------------------------------ callbacks
		db.AddCallback("on_start(self: GameObject)",
			"Chamada uma vez, depois que o script é carregado e chega ao primeiro update habilitado. `self` é o GameObject dono do script.");
		db.AddCallback("on_update(self: GameObject, dt: number)",
			"Chamada a cada frame em runtime. `dt` é o tempo desde o frame anterior, em segundos (limitado a 0.1).");

		// ----------------------------------------------------------- GameObject
		db.SetType("GameObject", "Handle de um GameObject da cena. Use a sintaxe com `:` (ex.: `self:get_name()`).");
		auto GO = [&](const char* sig, const char* doc) { db.AddMethod("GameObject", sig, doc); };
		GO("get_name() -> string", "Retorna o nome do GameObject.");
		GO("get_position() -> number, number, number", "Retorna a posição do Transform: `x, y, z`.");
		GO("set_position(x: number, y: number, z: number)", "Define a posição do Transform.");
		GO("get_rotation() -> number, number, number", "Retorna a rotação do Transform em graus: `x, y, z`.");
		GO("set_rotation(x: number, y: number, z: number)", "Define a rotação do Transform, em graus.");
		GO("get_scale() -> number, number, number", "Retorna a escala do Transform: `x, y, z`.");
		GO("set_scale(x: number, y: number, z: number)", "Define a escala do Transform.");
		GO("is_active() -> boolean", "Retorna `true` se o GameObject estiver ativo.");
		GO("set_active(value: boolean)", "Ativa ou desativa o GameObject.");
		GO("find_object(name: string) -> GameObject", "Procura um objeto pelo nome na mesma cena. Retorna o handle ou `nil`.");
		GO("get_component(type: string) -> @argfield", "Retorna um handle para o componente do tipo indicado (`Component.Transform`, `Component.Sprite`...) ou `nil` se o objeto não o tiver.");
		GO("clone() -> GameObject", "Clona o GameObject e sua hierarquia como irmão e devolve o handle da cópia.");
		db.SetParamValues("GameObject", "get_component", 0,
			{ "Component.Transform", "Component.Sprite", "Component.Label",
				"Component.AudioStream", "Component.Camera2D", "Component.Camera3D",
				"Component.Mesh" }, false);

		// ----------------------------------------------------------- Componentes
		db.SetType("ComponentHandle", "Handle de componente. Todos os componentes têm `is_enabled` e `set_enabled`.");
		db.AddMethod("ComponentHandle", "is_enabled() -> boolean", "Retorna se o componente está habilitado.");
		db.AddMethod("ComponentHandle", "set_enabled(value: boolean)", "Habilita ou desabilita o componente.");

		db.SetType("Transform", "Componente Transform.", "ComponentHandle");
		db.AddMethod("Transform", "get_position() -> number, number, number", "Posição `x, y, z`.");
		db.AddMethod("Transform", "set_position(x: number, y: number, z: number)", "Define a posição.");
		db.AddMethod("Transform", "get_rotation() -> number, number, number", "Rotação em graus `x, y, z`.");
		db.AddMethod("Transform", "set_rotation(x: number, y: number, z: number)", "Define a rotação em graus.");
		db.AddMethod("Transform", "get_scale() -> number, number, number", "Escala `x, y, z`.");
		db.AddMethod("Transform", "set_scale(x: number, y: number, z: number)", "Define a escala.");

		db.SetType("Sprite", "Componente Sprite.", "ComponentHandle");
		auto SP = [&](const char* sig, const char* doc) { db.AddMethod("Sprite", sig, doc); };
		SP("get_texture_path() -> string", "Caminho da textura.");
		SP("set_texture_path(path: string)", "Define o caminho da textura (relativo ao asset root da cena).");
		SP("get_pixels_per_unit() -> number", "Pixels por unidade.");
		SP("set_pixels_per_unit(value: number)", "Define os pixels por unidade.");
		SP("is_flip_x() -> boolean", "Espelhamento horizontal.");
		SP("set_flip_x(value: boolean)", "Define o espelhamento horizontal.");
		SP("is_flip_y() -> boolean", "Espelhamento vertical.");
		SP("set_flip_y(value: boolean)", "Define o espelhamento vertical.");
		SP("is_sprite_sheet_enabled() -> boolean", "Se o sprite sheet está habilitado.");
		SP("set_sprite_sheet_enabled(value: boolean)", "Habilita/desabilita o sprite sheet.");
		SP("get_sprite_sheet_frame_count() -> number", "Quantidade de frames do sprite sheet.");
		SP("set_sprite_sheet_frame_count(value: number)", "Define a quantidade de frames.");
		SP("get_sprite_sheet_start_frame() -> number", "Frame inicial.");
		SP("set_sprite_sheet_start_frame(value: number)", "Define o frame inicial.");
		SP("get_sprite_sheet_frame_width() -> number", "Largura de cada frame.");
		SP("set_sprite_sheet_frame_width(value: number)", "Define a largura de cada frame.");
		SP("get_sprite_sheet_frame_height() -> number", "Altura de cada frame.");
		SP("set_sprite_sheet_frame_height(value: number)", "Define a altura de cada frame.");
		SP("get_sprite_sheet_frames_per_second() -> number", "Velocidade da animação (frames por segundo).");
		SP("set_sprite_sheet_frames_per_second(value: number)", "Define a velocidade da animação.");

		db.SetType("Label", "Componente Label (texto).", "ComponentHandle");
		auto LB = [&](const char* sig, const char* doc) { db.AddMethod("Label", sig, doc); };
		LB("get_text() -> string", "Texto exibido.");
		LB("set_text(text: string)", "Define o texto exibido.");
		LB("get_font_path() -> string", "Caminho da fonte.");
		LB("set_font_path(path: string)", "Define o caminho da fonte.");
		LB("get_font_size() -> number", "Tamanho da fonte.");
		LB("set_font_size(size: number)", "Define o tamanho da fonte.");
		LB("get_color() -> number, number, number, number", "Cor `r, g, b, a` (canais de 0 a 1).");
		LB("set_color(r: number, g: number, b: number, a: number)", "Define a cor (canais de 0 a 1).");

		db.SetType("AudioStream", "Componente AudioStream.", "ComponentHandle");
		auto AU = [&](const char* sig, const char* doc) { db.AddMethod("AudioStream", sig, doc); };
		AU("get_audio_path() -> string", "Caminho do áudio.");
		AU("set_audio_path(path: string)", "Define o caminho do áudio.");
		AU("get_playback_mode() -> string", "Modo de reprodução (`AudioPlayback.Music` ou `AudioPlayback.SoundEffect`).");
		AU("set_playback_mode(mode: string)", "Define o modo de reprodução.");
		AU("is_auto_play() -> boolean", "Se toca automaticamente.");
		AU("set_auto_play(value: boolean)", "Define a reprodução automática.");
		AU("is_looping() -> boolean", "Se está em loop.");
		AU("set_looping(value: boolean)", "Define o loop.");
		AU("get_volume() -> number", "Volume (0 a 100).");
		AU("set_volume(value: number)", "Define o volume (0 a 100).");
		AU("is_playing() -> boolean", "Se está tocando.");
		AU("play() -> boolean", "Inicia a reprodução. Retorna se foi iniciada.");
		AU("stop()", "Para a reprodução.");
		db.SetParamValues("AudioStream", "set_playback_mode", 0, { "AudioPlayback.Music", "AudioPlayback.SoundEffect" }, false);

		db.SetType("Camera2D", "Componente de câmera ortográfica 2D.", "ComponentHandle");
		db.AddMethod("Camera2D", "is_current() -> boolean", "Retorna se esta é a câmera ativa da cena.");
		db.AddMethod("Camera2D", "set_current(value: boolean)", "Ativa ou desativa esta câmera como câmera atual.");
		db.AddMethod("Camera2D", "get_zoom() -> number", "Retorna o zoom da câmera (1 = enquadramento padrão).");
		db.AddMethod("Camera2D", "set_zoom(value: number)", "Define o zoom da câmera entre 0.05 e 50.");

		db.SetType("Camera3D", "Componente de câmera perspectiva 3D.", "ComponentHandle");
		db.AddMethod("Camera3D", "is_current() -> boolean", "Retorna se esta é a câmera 3D ativa da cena.");
		db.AddMethod("Camera3D", "set_current(value: boolean)", "Ativa ou desativa esta câmera como câmera 3D atual.");
		db.AddMethod("Camera3D", "get_field_of_view() -> number", "Retorna o campo de visão em graus.");
		db.AddMethod("Camera3D", "set_field_of_view(value: number)", "Define o campo de visão entre 1 e 179 graus.");
		db.AddMethod("Camera3D", "get_near_clip_plane() -> number", "Retorna o plano de recorte próximo.");
		db.AddMethod("Camera3D", "set_near_clip_plane(value: number)", "Define o plano de recorte próximo.");
		db.AddMethod("Camera3D", "get_far_clip_plane() -> number", "Retorna o plano de recorte distante.");
		db.AddMethod("Camera3D", "set_far_clip_plane(value: number)", "Define o plano de recorte distante.");

		db.SetType("Mesh", "Componente de geometria 3D.", "ComponentHandle");
		db.AddMethod("Mesh", "get_mesh_type() -> string", "Retorna a geometria (MeshType.Cube, Sphere, Cylinder, Capsule, Plane, Cone ou Torus).");
		db.AddMethod("Mesh", "set_mesh_type(type: string)", "Define a geometria usando um valor de MeshType.");
		db.AddMethod("Mesh", "get_color() -> number, number, number", "Retorna a cor RGB normalizada.");
		db.AddMethod("Mesh", "set_color(r: number, g: number, b: number)", "Define a cor RGB, com canais de 0 a 1.");
		db.AddMethod("Mesh", "get_opacity() -> number", "Retorna a opacidade entre 0 e 1.");
		db.AddMethod("Mesh", "set_opacity(value: number)", "Define a opacidade entre 0 e 1.");
		db.SetParamValues("Mesh", "set_mesh_type", 0,
			{ "MeshType.Cube", "MeshType.Sphere", "MeshType.Cylinder",
				"MeshType.Capsule", "MeshType.Plane", "MeshType.Cone",
				"MeshType.Torus" }, false);

		// -------------------------------------------------- tabelas globais
		db.SetType("ComponentTypes", "Seletores de tipo de componente para `get_component`.");
		db.AddGlobalVariable("Component", "ComponentTypes", "Seletores de tipo de componente para `self:get_component(...)`.");
		db.AddField("ComponentTypes", "Transform", "string", "Seletor do componente Transform.", true);
		db.AddField("ComponentTypes", "Sprite", "string", "Seletor do componente Sprite.", true);
		db.AddField("ComponentTypes", "Label", "string", "Seletor do componente Label.", true);
		db.AddField("ComponentTypes", "AudioStream", "string", "Seletor do componente AudioStream.", true);
		db.AddField("ComponentTypes", "Camera2D", "string", "Seletor do componente Camera2D.", true);
		db.AddField("ComponentTypes", "Camera3D", "string", "Seletor do componente Camera3D.", true);
		db.AddField("ComponentTypes", "Mesh", "string", "Seletor do componente Mesh.", true);

		db.SetType("MeshTypes", "Geometrias disponíveis para o componente Mesh.");
		db.AddGlobalVariable("MeshType", "MeshTypes", "Geometrias para Mesh.set_mesh_type.");
		db.AddField("MeshTypes", "Cube", "string", "Cubo.", true);
		db.AddField("MeshTypes", "Sphere", "string", "Esfera.", true);
		db.AddField("MeshTypes", "Cylinder", "string", "Cilindro.", true);
		db.AddField("MeshTypes", "Capsule", "string", "Cápsula.", true);
		db.AddField("MeshTypes", "Plane", "string", "Plano.", true);
		db.AddField("MeshTypes", "Cone", "string", "Cone.", true);
		db.AddField("MeshTypes", "Torus", "string", "Toro.", true);

		db.SetType("AudioPlaybackModes", "Modos de reprodução de áudio.");
		db.AddGlobalVariable("AudioPlayback", "AudioPlaybackModes", "Modos de reprodução de áudio.");
		db.AddField("AudioPlaybackModes", "Music", "string", "Música transmitida (streaming).", true);
		db.AddField("AudioPlaybackModes", "SoundEffect", "string", "Efeito sonoro em canais simultâneos.", true);

		db.SetType("Scene", "Operações sobre a cena atual.");
		db.AddGlobalVariable("Scene", "Scene", "Operações sobre a cena atual.");
		db.AddFunction("Scene", "instantiate(template: GameObject) -> GameObject",
			"Clona um GameObject existente da cena e cria a cópia como objeto raiz. Os scripts da cópia iniciam no próximo frame.");

		db.SetType("Input", "Consulta de teclado e mouse (use em `on_update`).");
		db.AddGlobalVariable("Input", "Input", "Consulta de teclado e mouse (use em `on_update`).");
		db.AddFunction("Input", "key_down(key: string) -> boolean", "`true` enquanto a tecla estiver pressionada. Nomes de scancode do SDL: \"a\", \"space\", \"left\", \"left shift\"...");
		db.AddFunction("Input", "key_pressed(key: string) -> boolean", "`true` somente no frame em que a tecla for pressionada.");
		db.AddFunction("Input", "key_released(key: string) -> boolean", "`true` somente no frame em que a tecla for solta.");
		db.AddFunction("Input", "mouse_button_down(button: string) -> boolean", "`true` enquanto o botão do mouse estiver pressionado.");
		db.AddFunction("Input", "mouse_button_pressed(button: string) -> boolean", "`true` somente no frame em que o botão for pressionado.");
		db.AddFunction("Input", "mouse_button_released(button: string) -> boolean", "`true` somente no frame em que o botão for solto.");
		db.AddFunction("Input", "mouse_position() -> number, number", "Posição do mouse `x, y` em pixels relativos à janela (origem no canto superior esquerdo).");

		std::vector<std::string> keys;
		for (char c = 'a'; c <= 'z'; ++c) keys.push_back(std::string(1, c));
		for (char c = '0'; c <= '9'; ++c) keys.push_back(std::string(1, c));
		for (int i = 1; i <= 12; ++i) keys.push_back("f" + std::to_string(i));
		for (const char* k : { "space", "return", "escape", "tab", "backspace", "delete", "insert", "home", "end",
			"pageup", "pagedown", "left", "right", "up", "down", "left shift", "right shift", "left ctrl",
			"right ctrl", "left alt", "right alt" })
			keys.push_back(k);
		for (const char* fn : { "key_down", "key_pressed", "key_released" })
			db.SetParamValues("Input", fn, 0, keys, true);
		const std::vector<std::string> buttons = { "left", "middle", "right", "x1", "x2" };
		for (const char* fn : { "mouse_button_down", "mouse_button_pressed", "mouse_button_released" })
			db.SetParamValues("Input", fn, 0, buttons, true);

		// ----------------------------------------------------------- FastNoiseLite
		db.SetType("FastNoiseLite", "Instância configurável do gerador FastNoiseLite.");
		auto FN = [&](const char* sig, const char* doc) { db.AddMethod("FastNoiseLite", sig, doc); };
		FN("set_seed(seed: number)", "Define a semente do gerador.");
		FN("set_frequency(frequency: number)", "Define a frequência do ruído.");
		FN("set_noise_type(noise_type: string)", "Define o algoritmo de ruído.");
		FN("set_rotation_type_3d(rotation_type: string)", "Define a rotação do domínio para ruído 3D.");
		FN("set_fractal_type(fractal_type: string)", "Define o tipo de fractal.");
		FN("set_fractal_octaves(octaves: number)", "Define o número de oitavas (de 1 a 64).");
		FN("set_fractal_lacunarity(lacunarity: number)", "Define a lacunaridade do fractal.");
		FN("set_fractal_gain(gain: number)", "Define o ganho do fractal.");
		FN("set_fractal_weighted_strength(strength: number)", "Define a intensidade ponderada do fractal.");
		FN("set_fractal_ping_pong_strength(strength: number)", "Define a intensidade PingPong.");
		FN("set_cellular_distance_function(distance_function: string)", "Define a métrica de distância do ruído celular.");
		FN("set_cellular_return_type(return_type: string)", "Define o valor retornado pelo ruído celular.");
		FN("set_cellular_jitter(jitter: number)", "Define a intensidade de jitter do ruído celular.");
		FN("set_domain_warp_type(warp_type: string)", "Define o algoritmo de domain warp.");
		FN("set_domain_warp_amp(amplitude: number)", "Define a amplitude do domain warp.");
		FN("get_noise_2d(x: number, y: number) -> number", "Amostra o ruído nas coordenadas 2D.");
		FN("get_noise_3d(x: number, y: number, z: number) -> number", "Amostra o ruído nas coordenadas 3D.");
		FN("domain_warp_2d(x: number, y: number) -> number, number", "Aplica domain warp e retorna as coordenadas 2D transformadas.");
		FN("domain_warp_3d(x: number, y: number, z: number) -> number, number, number", "Aplica domain warp e retorna as coordenadas 3D transformadas.");

		db.SetType("FastNoiseLiteNoiseTypes", "Tipos de ruído disponíveis.");
		for (const char* value : { "OpenSimplex2", "OpenSimplex2S", "Cellular", "Perlin", "ValueCubic", "Value" })
			db.AddField("FastNoiseLiteNoiseTypes", value, "string", "Tipo de ruído.", true);

		db.SetType("FastNoiseLiteFractalTypes", "Tipos de fractal disponíveis.");
		for (const char* value : { "None", "FBm", "Ridged", "PingPong", "DomainWarpProgressive", "DomainWarpIndependent" })
			db.AddField("FastNoiseLiteFractalTypes", value, "string", "Tipo de fractal.", true);

		db.SetType("FastNoiseLiteRotationTypes3D", "Tipos de rotação de domínio 3D.");
		for (const char* value : { "None", "ImproveXYPlanes", "ImproveXZPlanes" })
			db.AddField("FastNoiseLiteRotationTypes3D", value, "string", "Tipo de rotação 3D.", true);

		db.SetType("FastNoiseLiteCellularDistanceFunctions", "Funções de distância celular.");
		for (const char* value : { "Euclidean", "EuclideanSq", "Manhattan", "Hybrid" })
			db.AddField("FastNoiseLiteCellularDistanceFunctions", value, "string", "Função de distância.", true);

		db.SetType("FastNoiseLiteCellularReturnTypes", "Tipos de retorno celular.");
		for (const char* value : { "CellValue", "Distance", "Distance2", "Distance2Add", "Distance2Sub", "Distance2Mul", "Distance2Div" })
			db.AddField("FastNoiseLiteCellularReturnTypes", value, "string", "Tipo de retorno.", true);

		db.SetType("FastNoiseLiteDomainWarpTypes", "Tipos de domain warp.");
		for (const char* value : { "OpenSimplex2", "OpenSimplex2Reduced", "BasicGrid" })
			db.AddField("FastNoiseLiteDomainWarpTypes", value, "string", "Tipo de domain warp.", true);

		db.SetType("FastNoiseLiteModule", "Construtor e seletores de configuração do FastNoiseLite.");
		db.AddGlobalVariable("FastNoiseLite", "FastNoiseLiteModule", "Cria e configura geradores de ruído FastNoiseLite.");
		db.AddFunction("FastNoiseLiteModule", "new(seed?: number) -> FastNoiseLite",
			"Cria um gerador de ruído. A semente é opcional e usa 1337 por padrão.");
		db.AddField("FastNoiseLiteModule", "NoiseType", "FastNoiseLiteNoiseTypes", "Seletores de algoritmo de ruído.", true);
		db.AddField("FastNoiseLiteModule", "FractalType", "FastNoiseLiteFractalTypes", "Seletores de tipo fractal.", true);
		db.AddField("FastNoiseLiteModule", "RotationType3D", "FastNoiseLiteRotationTypes3D", "Seletores de rotação 3D.", true);
		db.AddField("FastNoiseLiteModule", "CellularDistanceFunction", "FastNoiseLiteCellularDistanceFunctions", "Seletores de distância celular.", true);
		db.AddField("FastNoiseLiteModule", "CellularReturnType", "FastNoiseLiteCellularReturnTypes", "Seletores de retorno celular.", true);
		db.AddField("FastNoiseLiteModule", "DomainWarpType", "FastNoiseLiteDomainWarpTypes", "Seletores de domain warp.", true);

		db.SetParamValues("FastNoiseLite", "set_noise_type", 0,
			{ "FastNoiseLite.NoiseType.OpenSimplex2", "FastNoiseLite.NoiseType.OpenSimplex2S", "FastNoiseLite.NoiseType.Cellular",
				"FastNoiseLite.NoiseType.Perlin", "FastNoiseLite.NoiseType.ValueCubic", "FastNoiseLite.NoiseType.Value" }, false);
		db.SetParamValues("FastNoiseLite", "set_fractal_type", 0,
			{ "FastNoiseLite.FractalType.None", "FastNoiseLite.FractalType.FBm", "FastNoiseLite.FractalType.Ridged",
				"FastNoiseLite.FractalType.PingPong", "FastNoiseLite.FractalType.DomainWarpProgressive",
				"FastNoiseLite.FractalType.DomainWarpIndependent" }, false);
		db.SetParamValues("FastNoiseLite", "set_rotation_type_3d", 0,
			{ "FastNoiseLite.RotationType3D.None", "FastNoiseLite.RotationType3D.ImproveXYPlanes",
				"FastNoiseLite.RotationType3D.ImproveXZPlanes" }, false);
		db.SetParamValues("FastNoiseLite", "set_cellular_distance_function", 0,
			{ "FastNoiseLite.CellularDistanceFunction.Euclidean", "FastNoiseLite.CellularDistanceFunction.EuclideanSq",
				"FastNoiseLite.CellularDistanceFunction.Manhattan", "FastNoiseLite.CellularDistanceFunction.Hybrid" }, false);
		db.SetParamValues("FastNoiseLite", "set_cellular_return_type", 0,
			{ "FastNoiseLite.CellularReturnType.CellValue", "FastNoiseLite.CellularReturnType.Distance",
				"FastNoiseLite.CellularReturnType.Distance2", "FastNoiseLite.CellularReturnType.Distance2Add",
				"FastNoiseLite.CellularReturnType.Distance2Sub", "FastNoiseLite.CellularReturnType.Distance2Mul",
				"FastNoiseLite.CellularReturnType.Distance2Div" }, false);
		db.SetParamValues("FastNoiseLite", "set_domain_warp_type", 0,
			{ "FastNoiseLite.DomainWarpType.OpenSimplex2", "FastNoiseLite.DomainWarpType.OpenSimplex2Reduced",
				"FastNoiseLite.DomainWarpType.BasicGrid" }, false);
	}
}
