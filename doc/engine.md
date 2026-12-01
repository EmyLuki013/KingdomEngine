# Visão geral da KingdomEngine

KingdomEngine é uma engine C++ para jogos 2D. A janela e os eventos usam SDL2; a renderização usa OpenGL 2 ou 3, com GLM para matemática. A engine inclui gerenciamento de cenas e objetos, componentes, renderização de sprites, integração com Dear ImGui e scripts Lua.

## Começar

O projeto atualmente tem como alvo Windows 10/11. Instale o Visual Studio usado pelo script de build e execute na raiz do repositório:

```bat
BuildWindows.bat
RunWindows.bat
```

`BuildWindows.bat` gera a solução Premake para Visual Studio e compila Release x64. `RunWindows.bat` inicia `bin\KingdomEditor.exe`. Mais detalhes do fluxo do editor estão no [README](../README.md).

## Estrutura do repositório

| Caminho | Conteúdo |
| --- | --- |
| `KingdomEngine/include/KingdomEngine/` | Headers públicos da engine. |
| `KingdomEngine/src/` | Implementação de aplicação, cenas, renderização e interface. |
| `KingdomEditor/` | Aplicação de edição de projetos e cenas. |
| `ThirdParty/` | Dependências usadas pelo build. |
| `resources/` | Shaders e outros recursos usados pela engine. |
| `doc/` | Documentação da engine, classes, componentes e API Lua. |

O header agregador para os tipos mais usados é [`KingdomEngine.h`](../KingdomEngine/include/KingdomEngine/KingdomEngine.h). A API C++ está no namespace `KE`; consulte o [catálogo de classes](./classes.md).

## Ciclo principal

Uma aplicação deriva de `KE::Application` e implementa `OnEvent`, `OnReady` e `OnUpdate`. Aplicações que exibem a interface ImGui também implementam os callbacks de menu, dockspace e renderização ImGui.

De forma resumida, `Application::Run()`:

1. Chama `OnReady()` e inicia a contagem do tempo entre frames (`deltaTime`, em segundos, limitado a 0,1).
2. Processa a atualização da aplicação e seleciona a cena de runtime ou a cena ativa do `SceneManager`.
3. Prepara recursos, atualiza a cena quando está em runtime e renderiza seus objetos no framebuffer.
4. Desenha o dockspace e a interface da aplicação, apresenta o frame e processa eventos.

No editor, a cena aberta para edição não é atualizada como jogo. Ao iniciar o jogo, a aplicação carrega uma cena de runtime separada; parar o jogo descarta essa instância sem substituir a cena de edição.

## Cenas e hierarquia

`SceneManager` mantém uma cena ativa. Cada `Scene` contém objetos raiz; cada `GameObject` pode conter filhos, e sua hierarquia é atualizada/renderizada recursivamente. Objetos recebem IDs únicos dentro da cena e têm um componente `Transform` obrigatório.

Entre objetos irmãos, a ordem numérica menor é desenhada por último e aparece por cima. No painel Objects, arraste um objeto para antes/depois de outro irmão; também é possível definir a posição numérica em **Render Order**, no painel Properties. A reordenação não altera o parent do objeto.

No painel Objects, use **Ctrl+C** para copiar, **Ctrl+V** para colar como irmão do objeto selecionado e **Ctrl+D** para duplicar. O menu de contexto do botão direito oferece as mesmas ações. A cópia inclui recursivamente todos os filhos e componentes e gera IDs novos; o clipboard permanece disponível entre cenas enquanto o editor estiver aberto.

As cenas são armazenadas como JSON versionado com extensão `.scene`. O formato atual é versão 11 e o carregador também aceita versões anteriores de 1 a 10. Componentes e propriedades suportados estão listados em [Componentes](./components.md).

O asset root da cena é usado para resolver caminhos relativos de texturas e scripts. O editor configura esse caminho ao abrir ou executar uma cena de projeto.

## Renderização e interface

`Renderer` inicializa o contexto OpenGL e o framebuffer. Durante a renderização da cena, os objetos recebem a matriz de câmera e a transformação mundial; o componente `Sprite` usa isso para desenhar a imagem. A projeção usada atualmente é ortográfica.

Dear ImGui é integrado pelo `ImGuiManager`. O editor registra suas janelas e menus com os respectivos managers, que cuidam do ciclo de renderização e do dockspace.

No Viewport, a barra de ferramentas oferece seleção, mover, rotacionar e escalar, também acessíveis por `Q`, `W`, `E` e `R`. Com um objeto selecionado, arraste as alças do gizmo para editar o Transform: mover usa os eixos globais X/Y ou o centro para mover livremente; rotação altera o eixo Z; escala usa os eixos locais X/Y, e a alça central altera ambos ao mesmo tempo. A roda do mouse controla o zoom e `Ctrl` + botão direito move a câmera. O gizmo e os ícones são desenhados pelo ImGui, sem texturas ou bibliotecas adicionais.

## Scripts

Scripts são arquivos Lua associados a um GameObject por `ScriptComponent`. Cada componente cria seu próprio estado Lua e abre as bibliotecas padrão. A API exposta aos scripts é pequena e focada no próprio objeto e em localizar outro objeto da mesma cena; não há binding geral das classes C++ para Lua.

Veja [API Lua](./lua-api.md) para callbacks, métodos disponíveis e exemplo.
