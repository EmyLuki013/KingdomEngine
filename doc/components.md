# Componentes

Os componentes adicionam comportamento a um [`GameObject`](../KingdomEngine/include/KingdomEngine/Scene/GameObject.h). No momento, a engine possui `Transform`, `Camera2D`, `Camera3D`, `Mesh`, `Sprite`, `Label`, `AudioStream` e `Script`.

## Modos de cena

Cada cena pode ser marcada como **2D**, **3D** ou **Hybrid** no seletor da barra de ferramentas do Viewport. Cenas novas começam em 2D; arquivos de cena antigos sem o campo `mode` também são carregados como 2D.

- O modo 2D preserva a câmera ortográfica, grade e ferramentas 2D do editor.
- Os modos 3D e Hybrid habilitam uma câmera de editor em perspectiva, com órbita pelo botão direito, pan pelo botão do meio ou Ctrl + botão direito, e zoom pela roda do mouse. A câmera navega ao redor da origem; mudar a câmera do editor não altera objetos nem a câmera de jogo.
- Nos modos 3D e Hybrid, o Viewport exibe um grid em perspectiva no plano XZ (Y = 0), com os eixos X e Z destacados. O grid é uma indicação visual do editor e não faz parte da cena em runtime.
- O gizmo do Viewport oferece seleção, mover, rotacionar e escalar pelos eixos locais X/Y/Z em cenas 3D e Hybrid; os atalhos continuam sendo Q/W/E/R.
- O componente `Mesh` desenha uma geometria primitiva com shader 3D, iluminação direcional simples e teste de profundidade. Escolha entre Cube, Sphere, Cylinder, Capsule, Plane, Cone e Torus. Geometria, cor e opacidade são configuráveis no painel Properties e salvas na cena. O mesh aparece no Viewport e durante a execução em cenas 3D/Hybrid. Meshes transparentes são desenhados na ordem dos componentes.
- Sprite e Label continuam disponíveis e são projetados pela câmera do editor nos modos 3D/Hybrid. Pixels totalmente transparentes dos sprites não escrevem profundidade, permitindo que meshes atrás deles continuem visíveis.

## Regras gerais

- Todo GameObject recebe um `Transform` automaticamente. Ele não pode ser removido.
- `GameObject::AddComponent<T>()` devolve o componente existente se já houver um daquele tipo; não cria duplicatas.
- Componentes com `Enabled` desligado não recebem `Update`, `PrepareRender` nem `Render`.
- Desativar o GameObject também interrompe a atualização e renderização dos filhos.
- `Transform`, `Camera2D`, `Camera3D`, `Mesh`, `Sprite`, `Label`, `AudioStream` e `Script` são os tipos serializados no arquivo de cena atual.

## Transform

Define a transformação local do GameObject:

| Propriedade | Padrão | Descrição |
| --- | --- | --- |
| `position` | `(0, 0, 0)` | Posição local. |
| `rotation` | `(0, 0, 0)` | Rotação local em graus, aplicada nos eixos X, Y e Z. |
| `scale` | `(1, 1, 1)` | Escala local. |

A matriz local é composta por translação, rotações X/Y/Z e escala. Na hierarquia, a matriz mundial combina a matriz do pai com a matriz local do objeto. Desabilitar o Transform faz a renderização usar uma matriz local identidade, sem remover os outros componentes do objeto.

No editor, os valores são alterados no painel Properties. Em C++, as propriedades são campos `glm::vec3` públicos de [`Transform`](../KingdomEngine/include/KingdomEngine/Scene/Transform.h).

## Camera2D

[`Camera2DComponent`](../KingdomEngine/include/KingdomEngine/Scene/Camera2DComponent.h) define o enquadramento ortográfico usado durante a execução. A posição e a rotação Z vêm do Transform do próprio GameObject e dos seus pais.

- **Current** seleciona a câmera ativa da cena. Só uma câmera pode estar selecionada por vez.
- **Zoom** controla o enquadramento: `1` mantém o tamanho padrão da cena; valores maiores aproximam e menores afastam.
- A câmera precisa estar habilitada, marcada como Current e em um GameObject ativo para ser usada.
- Se não houver câmera ativa, a execução mantém o enquadramento padrão existente, centrado na origem.
- A câmera do editor permanece independente: mover ou aplicar zoom no painel Viewport não altera a câmera de jogo.
- O Viewport mostra um ícone sobre objetos com Camera2D.
- O estado Current, Enabled e Zoom é salvo no arquivo da cena. Cenas antigas sem Camera2D continuam válidas.
- Scripts Lua podem acessar a câmera com `self:get_component(Component.Camera2D)` e consultar ou alterar `is_current`, `set_current`, `get_zoom` e `set_zoom`.

No editor, adicione **Camera 2D** pelo menu **Add Component**, marque **Current** para ativá-la e ajuste o Zoom. Uma câmera adicionada pelo painel Properties é ativada automaticamente.

## Camera3D

[`Camera3DComponent`](../KingdomEngine/include/KingdomEngine/Scene/Camera3DComponent.h) define uma câmera perspectiva para cenas 3D e Hybrid. A posição e a orientação vêm do Transform do GameObject e de seus pais; a câmera aponta para o eixo local `-Z` e usa `+Y` como cima.

- **Current** seleciona a câmera 3D ativa da cena. Só uma Camera3D pode estar ativa por vez; a seleção é independente da Camera2D.
- **Field of View** define o campo vertical de visão em graus (1–179; padrão 60).
- **Near Clip** e **Far Clip** definem os planos de recorte (padrões 0.01 e 10000). O plano próximo deve ser maior que zero e menor que o distante.
- A Camera3D é usada durante a execução em cenas 3D/Hybrid quando está habilitada, marcada como Current e em um GameObject ativo. Sem uma Camera3D atual, a engine mantém o enquadramento 2D padrão.
- A câmera de edição do Viewport é independente da Camera3D da cena.
- O Viewport mostra um ícone sobre objetos com Camera3D; na visualização 3D, o ícone permanece voltado para a câmera do editor.
- Enabled, Current, FOV e planos de recorte são salvos no arquivo da cena. Cenas anteriores continuam válidas.
- Lua acessa a câmera com `self:get_component(Component.Camera3D)`; ela oferece `is_current`, `set_current`, `get_field_of_view`, `set_field_of_view`, `get_near_clip_plane`, `set_near_clip_plane`, `get_far_clip_plane` e `set_far_clip_plane`.

No editor, adicione **Camera 3D** pelo menu **Add Component**. Ela é marcada como atual automaticamente; posicione e rotacione seu GameObject para enquadrar a cena.

## Sprite

[`SpriteComponent`](../KingdomEngine/include/KingdomEngine/Scene/SpriteComponent.h) desenha uma textura no objeto usando a transformação da hierarquia.

- `SetTexturePath(path)` escolhe a imagem; o caminho é serializado junto com o componente.
- `SetPixelsPerUnit(value)` define quantos pixels da imagem correspondem a uma unidade do mundo; o padrão é `100`. Por exemplo, uma textura de 200 × 100 pixels ocupa 2 × 1 unidades antes da escala do Transform.
- **Flip X** espelha a imagem horizontalmente e **Flip Y** espelha verticalmente; as opções também se aplicam aos quadros do Sprite Sheet.
- **Sprite Sheet** habilita a animação automática em loop. Configure o índice inicial zero-based, a quantidade de quadros, a largura e altura de cada quadro em pixels e a taxa em quadros por segundo (padrão: `12`). A contagem indica quantos quadros consecutivos usar a partir do índice inicial; por exemplo, início `5` e contagem `3` percorrem os quadros `5`, `6` e `7`. Os quadros são lidos da esquerda para a direita e de cima para baixo; o intervalo deve caber na textura. O tamanho do Sprite passa a usar as dimensões de um quadro.
- Caminhos relativos são resolvidos em relação ao asset root da cena. Se não houver asset root, são resolvidos pelo diretório de trabalho.
- O editor oferece um seletor de texturas para arquivos PNG, JPG/JPEG, BMP e TGA.
- Uma imagem vazia ou que ainda não pode ser carregada não produz desenho.

No editor, adicione o componente pelo menu **Add Component**, escolha a textura em **Select Texture** e ajuste **Pixels Per Unit** se necessário. Ative **Sprite Sheet** para configurar e visualizar o recorte; a animação avança durante a execução do jogo. O tamanho em unidades do mundo preserva a proporção da imagem ou do quadro e ainda é multiplicado pela escala do Transform.

## Label

[`LabelComponent`](../KingdomEngine/include/KingdomEngine/Scene/LabelComponent.h) renderiza texto UTF-8 como uma textura usando SDL_ttf.

- `SetText(text)` define o conteúdo.
- `SetFontPath(path)` escolhe um arquivo TTF; um caminho relativo usa o asset root da cena. Se estiver vazio, a engine usa `Roboto-Regular.ttf` dos recursos distribuídos com ela.
- `SetFontSize(size)` define o tamanho de rasterização entre 1 e 512.
- `SetColor(color)` define a cor RGBA normalizada entre 0 e 1.
- A posição, rotação e escala do texto vêm do `Transform` do GameObject; o texto é centralizado na origem do objeto.

No editor, adicione **Label** pelo menu **Add Component** e edite texto, fonte, tamanho e cor no painel Properties.

## AudioStream

[`AudioStreamComponent`](../KingdomEngine/include/KingdomEngine/Scene/AudioStreamComponent.h) reproduz um arquivo de áudio durante a execução usando SDL_mixer.

- **Playback Mode** define o tipo de reprodução: **Music** transmite uma faixa de música e mantém o comportamento anterior; **Sound Effect** carrega o áudio como efeito e reproduz em canais SDL_mixer.
- A música usa o canal dedicado do SDL_mixer; efeitos usam até 32 canais independentes. Assim, trilha sonora e efeitos podem tocar simultaneamente, e vários efeitos podem se sobrepor. Se todos os canais de efeitos estiverem ocupados, a tentativa de reprodução falha e é registrada no log.
- Use **Music** para faixas longas e arquivos MIDI; **Sound Effect** para efeitos curtos. Os formatos aceitos dependem dos codecs disponíveis no SDL_mixer.
- `SetAudioPath(path)` escolhe o arquivo; caminhos relativos usam o asset root da cena.
- Com **Auto Play** ligado (padrão), o áudio começa quando a cena entra em execução; desligue a opção para iniciar manualmente com `Play()`.
- O loop fica ligado por padrão (para **Sound Effect**, normalmente desligue **Loop**) e pode ser alterado com `SetLooping`.
- `SetVolume(volume)` usa porcentagem, de 0 a 100.
- Apenas uma faixa **Music** pode tocar por vez; iniciar outra substitui a faixa anterior. Cada efeito pode iniciar várias reproduções sobrepostas. Desabilitar ou remover o componente interrompe suas reproduções.

No editor, selecione **AudioStream** pelo menu **Add Component**, escolha o modo em **Playback Mode** e o arquivo em **Select Audio**. O seletor inclui WAV, MP3, OGG, FLAC e MIDI; MIDI exige o modo **Music**.

## Lua Script

[`ScriptComponent`](../KingdomEngine/include/KingdomEngine/Scene/ScriptComponent.h) executa um arquivo Lua anexado ao GameObject. O script é carregado apenas durante a execução do jogo, não enquanto a cena está sendo editada.

- `SetScriptPath(path)` define o arquivo; caminhos relativos usam o asset root da cena.
- No primeiro update habilitado, o componente carrega o arquivo e chama `on_start(self)`, se definida.
- A cada update seguinte, chama `on_update(self, dt)`, se definida.
- Em `on_update`, a tabela global `Input` oferece consultas para teclado e mouse, incluindo estado e transições de botões, além da posição do mouse em pixels relativos à janela.
- O estado ativo do GameObject pode ser consultado com `self:is_active()` e alterado com `self:set_active(value)`.
- Scripts podem obter `Transform`, `Sprite`, `Label` e `AudioStream` com `self:get_component(Component.Tipo)` e alterar suas propriedades por meio de métodos Lua; consulte [Lua API](./lua-api.md) para a lista.
- As funções de callback são opcionais. Um erro de carregamento ou callback é enviado ao log e interrompe a execução daquele componente.

As funções acessíveis ao script e os detalhes do argumento `self` estão em [Lua API](./lua-api.md).