# API Lua

## Estado atual

A engine **não exporta suas classes C++ como classes Lua**. O `ScriptComponent` entrega ao script handles userdata para `GameObject` e componentes, além de tabelas globais com APIs específicas. Os bindings C API estão organizados em módulos internos de `KingdomEngine/src/Scripting`: infraestrutura comum, GameObject, Scene, componentes e Input. O agregador `RegisterLuaBindings` registra os módulos ao criar o estado de cada script. Novas APIs devem ser adicionadas ao módulo de seu domínio e registradas pelo agregador. Isso não dá acesso geral a `Scene`, renderer ou outras classes C++.

Cada `ScriptComponent` cria um estado Lua próprio e abre as bibliotecas padrão. O script é carregado a partir do caminho configurado no componente; caminhos relativos são resolvidos em relação ao asset root da cena.

## Callbacks

As duas funções são opcionais. O argumento `self` é o handle do GameObject que possui o script.

| Callback | Quando é chamado | Argumentos |
| --- | --- | --- |
| `on_start(self)` | Uma vez, depois que o script é carregado e chega ao primeiro update habilitado. | O GameObject que contém o componente. |
| `on_update(self, dt)` | Em cada frame de runtime depois de `on_start`. | O GameObject e o tempo desde o frame anterior, em segundos. |

`dt` é limitado a `0.1` segundo pelo loop principal. Se uma callback não estiver definida, ela é ignorada. Se o carregamento ou uma callback falhar, o erro é escrito no log e aquele componente deixa de executar até que seu caminho de script seja alterado.

## Métodos de `self`

Os métodos usam a sintaxe Lua com `:`; `self` é passado automaticamente como primeiro argumento.

| Chamada | Resultado / efeito |
| --- | --- |
| `self:get_name()` | Retorna o nome como string. |
| `self:get_position()` | Retorna três números: `x, y, z`. |
| `self:set_position(x, y, z)` | Define a posição do Transform. |
| `self:get_rotation()` | Retorna três números: `x, y, z`, em graus. |
| `self:set_rotation(x, y, z)` | Define a rotação do Transform, em graus. |
| `self:get_scale()` | Retorna três números: `x, y, z`. |
| `self:set_scale(x, y, z)` | Define a escala do Transform. |
| `self:is_active()` | Retorna `true` se o GameObject estiver ativo, ou `false` caso contrário. |
| `self:set_active(value)` | Ativa ou desativa o GameObject. Use `true` ou `false`. |
| `self:find_object(name)` | Procura pelo nome na mesma cena e retorna outro handle ou `nil`. |
| `self:get_component(Component.Type)` | Retorna um handle para o componente ou `nil` se o objeto não o tiver. |
| `self:clone()` | Clona o GameObject e sua hierarquia como irmão, retornando um handle para a cópia. |

As funções `set_*` não retornam valor. Os setters de posição, rotação e escala atualizam a cena para que o editor reconheça as alterações.

## Clonar e instanciar GameObjects

`self:clone()` cria uma cópia do próprio objeto, seus filhos e componentes, como irmão do original. `Scene.instantiate(template)` clona um handle existente na mesma cena e cria a cópia como objeto raiz. Ambas as funções retornam o handle da nova cópia, preservam as propriedades e criam IDs novos; os scripts da cópia iniciam no próximo frame. A engine ainda não possui assets Prefab: o template precisa existir na cena, por exemplo encontrado com `self:find_object(name)`.

```lua
local template = self:find_object("ProjectileTemplate")
if template then
    local projectile = Scene.instantiate(template)
    local transform = projectile:get_component(Component.Transform)
    if transform then
        transform:set_position(0, 0, 0)
    end
end
```

Uma cópia feita por `self:clone()` mantém o pai do original e é inserida ao lado dele. `Scene.instantiate(template)` cria a cópia na raiz da cena.

## Componentes acessados por Lua

`Component` é uma tabela de seletores: `Component.Transform`, `Component.Sprite`, `Component.Label`, `Component.AudioStream`, `Component.Camera2D`, `Component.Camera3D` e `Component.Mesh`. Passe um deles para `self:get_component(...)`. Os handles retornados oferecem métodos de leitura e escrita e não expõem diretamente os objetos C++.

Todos os componentes oferecem:

| Chamada | Resultado / efeito |
| --- | --- |
| `component:is_enabled()` | Retorna se o componente está habilitado. |
| `component:set_enabled(value)` | Habilita ou desabilita o componente. |

Métodos específicos:

| Tipo | Métodos |
| --- | --- |
| `Transform` | `get_position()` / `set_position(x, y, z)`, `get_rotation()` / `set_rotation(x, y, z)`, `get_scale()` / `set_scale(x, y, z)`. Os getters retornam três números. |
| `Sprite` | `get_texture_path()` / `set_texture_path(path)`, `get_pixels_per_unit()` / `set_pixels_per_unit(value)`, `is_flip_x()` / `set_flip_x(value)`, `is_flip_y()` / `set_flip_y(value)`, `is_sprite_sheet_enabled()` / `set_sprite_sheet_enabled(value)`, além de `get_*` / `set_*` para `sprite_sheet_frame_count`, `sprite_sheet_start_frame`, `sprite_sheet_frame_width`, `sprite_sheet_frame_height` e `sprite_sheet_frames_per_second`. |
| `Label` | `get_text()` / `set_text(text)`, `get_font_path()` / `set_font_path(path)`, `get_font_size()` / `set_font_size(size)`, `get_color()` / `set_color(r, g, b, a)`. A cor usa canais de 0 a 1; `get_color()` retorna quatro números. |
| `AudioStream` | `get_audio_path()` / `set_audio_path(path)`, `get_playback_mode()` / `set_playback_mode(mode)`, `is_auto_play()` / `set_auto_play(value)`, `is_looping()` / `set_looping(value)`, `get_volume()` / `set_volume(value)` (0 a 100), `is_playing()`, `play()` e `stop()`. `play()` retorna se a reprodução foi iniciada. |
| `Camera2D` | `is_current()`, `set_current(value)`, `get_zoom()` e `set_zoom(value)` (de 0.05 a 50). |
| `Camera3D` | `is_current()`, `set_current(value)`, `get_field_of_view()` / `set_field_of_view(value)` (1–179 graus), `get_near_clip_plane()` / `set_near_clip_plane(value)` e `get_far_clip_plane()` / `set_far_clip_plane(value)`. |
| `Mesh` | `get_mesh_type()` / `set_mesh_type(type)` (`MeshType.Cube`, `Sphere`, `Cylinder`, `Capsule`, `Plane`, `Cone` ou `Torus`), `get_color()` / `set_color(r, g, b)` e `get_opacity()` / `set_opacity(value)` (cor e opacidade entre 0 e 1). |

`MeshType` disponibiliza os seletores das geometrias suportadas. Exemplo:

```lua
local mesh = self:get_component(Component.Mesh)
if mesh then
    mesh:set_mesh_type(MeshType.Sphere)
    mesh:set_color(0.2, 0.7, 1.0)
    mesh:set_opacity(0.85)
end
```

`AudioPlayback.Music` seleciona música transmitida e `AudioPlayback.SoundEffect` seleciona efeitos em canais simultâneos. Por exemplo:

```lua
local audio = self:get_component(Component.AudioStream)
if audio then
    audio:set_playback_mode(AudioPlayback.SoundEffect)
    audio:play()
end
```

Exemplo: alterar um Sprite em runtime e consultar seu Transform:

```lua
local sprite = self:get_component(Component.Sprite)
if sprite then
    sprite:set_flip_x(true)
end

local transform = self:get_component(Component.Transform)
if transform then
    local x, y, z = transform:get_position()
    transform:set_position(x + 1, y, z)
end
```

Chamar um método específico de outro tipo de componente gera erro Lua. Os setters preservam as validações já aplicadas pelos componentes nativos.

## Input

A tabela global `Input` permite consultar teclado e mouse durante `on_update`. Os nomes de tecla seguem os nomes de scancode aceitos pelo SDL, como `"a"`, `"space"`, `"left"` e `"left shift"`.

| Chamada | Resultado |
| --- | --- |
| `Input.key_down(key)` | `true` enquanto a tecla estiver mantida pressionada. |
| `Input.key_pressed(key)` | `true` somente no frame em que a tecla for pressionada. |
| `Input.key_released(key)` | `true` somente no frame em que a tecla for solta. |

As consultas de pressed/released registram transições SDL; eventos de repetição do teclado não geram novos presses. Uma tecla desconhecida causa um erro Lua com o nome do argumento. Ao perder o foco da janela, o estado de teclas mantidas é limpo.

| Chamada | Resultado |
| --- | --- |
| `Input.mouse_button_down(button)` | `true` enquanto o botão estiver mantido pressionado. |
| `Input.mouse_button_pressed(button)` | `true` somente no frame em que o botão for pressionado. |
| `Input.mouse_button_released(button)` | `true` somente no frame em que o botão for solto. |
| `Input.mouse_position()` | Retorna dois números inteiros: `x, y` em pixels relativos à janela, com origem no canto superior esquerdo. |

Os nomes dos botões são `"left"`, `"middle"`, `"right"`, `"x1"` e `"x2"`. Um nome desconhecido gera erro Lua. No editor, a posição é relativa à janela inteira, não ao painel Game.

## FastNoiseLite

A tabela global `FastNoiseLite` cria instâncias independentes da biblioteca FastNoiseLite 1.1.1, incluída sob sua licença MIT em `ThirdParty/FastNoiseLite`. Cada instância mantém seu próprio seed e configurações:

```lua
local noise = FastNoiseLite.new(42) -- seed é opcional; padrão 1337
noise:set_noise_type(FastNoiseLite.NoiseType.Perlin)
noise:set_frequency(0.03)
noise:set_fractal_type(FastNoiseLite.FractalType.FBm)
noise:set_fractal_octaves(5)

local value = noise:get_noise_2d(12.5, 8.0)
local value3D = noise:get_noise_3d(12.5, 8.0, 3.0)
```

`get_noise_2d(x, y)` e `get_noise_3d(x, y, z)` retornam valores de ruído normalmente limitados entre `-1` e `1`. A frequência padrão é `0.01`; aumentá-la produz variações mais rápidas no espaço. Coordenadas e propriedades numéricas devem ser finitas. O número de oitavas aceita valores entre 1 e 64.

Os setters disponíveis são `set_seed`, `set_frequency`, `set_noise_type`, `set_rotation_type_3d`, `set_fractal_type`, `set_fractal_octaves`, `set_fractal_lacunarity`, `set_fractal_gain`, `set_fractal_weighted_strength`, `set_fractal_ping_pong_strength`, `set_cellular_distance_function`, `set_cellular_return_type`, `set_cellular_jitter`, `set_domain_warp_type` e `set_domain_warp_amp`.

Os tipos são selecionados pelas tabelas `FastNoiseLite.NoiseType` (`OpenSimplex2`, `OpenSimplex2S`, `Cellular`, `Perlin`, `ValueCubic`, `Value`), `FractalType` (`None`, `FBm`, `Ridged`, `PingPong`, `DomainWarpProgressive`, `DomainWarpIndependent`), `RotationType3D`, `CellularDistanceFunction`, `CellularReturnType` e `DomainWarpType`. Por exemplo, `noise:set_noise_type(FastNoiseLite.NoiseType.Perlin)`. Passar um valor de enum desconhecido gera erro Lua.

`domain_warp_2d(x, y)` e `domain_warp_3d(x, y, z)` retornam as coordenadas deformadas, sem alterar os valores originais. Para deformação fractal, configure `FractalType.DomainWarpProgressive` ou `DomainWarpIndependent`; os tipos `FBm`, `Ridged` e `PingPong` se aplicam a `get_noise_*`.

## Exemplo

```lua
function on_start(self)
    print("Iniciando: " .. self:get_name())
end

function on_update(self, dt)
    local x, y, z = self:get_position()
    if Input.key_down("d") then
        x = x + 5 * dt
    end
    if Input.key_down("a") then
        x = x - 5 * dt
    end
    if Input.key_pressed("space") then
        print("Pulo!")
    end
    if Input.mouse_button_pressed("left") then
        local mouseX, mouseY = Input.mouse_position()
        print("Clique em " .. mouseX .. ", " .. mouseY)
    end
    self:set_position(x, y, z)
end
```

Scripts não executam enquanto a cena está em edição. Inicie o jogo no editor com **Run (F5)** e encerre com **Stop (Shift+F5)**.
