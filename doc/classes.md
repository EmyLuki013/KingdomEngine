# Classes públicas da engine

As classes abaixo pertencem ao namespace C++ `KE`. O ponto de entrada de includes da engine é [`KingdomEngine.h`](../KingdomEngine/include/KingdomEngine/KingdomEngine.h); alguns tipos de baixo nível podem ser incluídos diretamente pelo próprio header listado.

## Aplicação e plataforma

| Classe | Responsabilidade | Header |
| --- | --- | --- |
| `Application` | Controla a janela, o loop principal, eventos, renderização e ciclo de vida da cena de runtime. A aplicação cliente implementa os callbacks virtuais. | [Application.h](../KingdomEngine/include/KingdomEngine/Core/Application.h) |
| `Window` | Cria e atualiza uma janela SDL, guarda suas propriedades e arquivos arrastados para dentro dela. | [Window.h](../KingdomEngine/include/KingdomEngine/Core/Window.h) |
| `Event`, `EventListener`, `EventManager` | Tipos e despachante global de eventos simples da engine. | [Event.h](../KingdomEngine/include/KingdomEngine/Events/Event.h) |
| `ApplicationEvent`, `ImGuiEvent` | Listeners usados pela aplicação e pelo sistema ImGui. | [ApplicationEvent.h](../KingdomEngine/include/KingdomEngine/Events/ApplicationEvent.h), [ImGuiEvent.h](../KingdomEngine/include/KingdomEngine/Events/ImGuiEvent.h) |

## Cenas e objetos

| Classe | Responsabilidade | Header |
| --- | --- | --- |
| `SceneManager` | Mantém a cena ativa, seu caminho e asset root; carrega e salva cenas. | [SceneManager.h](../KingdomEngine/include/KingdomEngine/Scene/SceneManager.h) |
| `Scene` | Guarda a hierarquia de objetos, atualiza e renderiza a cena e lê/salva seu formato JSON. | [Scene.h](../KingdomEngine/include/KingdomEngine/Scene/Scene.h) |
| `GameObject` | Nó da hierarquia que possui nome, estado ativo, filhos e componentes. | [GameObject.h](../KingdomEngine/include/KingdomEngine/Scene/GameObject.h) |
| `Component` | Classe base para componentes, com estado `Enabled` e callbacks de atualização/renderização. | [Component.h](../KingdomEngine/include/KingdomEngine/Scene/Component.h) |
| `Transform`, `SpriteComponent`, `ScriptComponent` | Componentes integrados atualmente. | [Transform.h](../KingdomEngine/include/KingdomEngine/Scene/Transform.h), [SpriteComponent.h](../KingdomEngine/include/KingdomEngine/Scene/SpriteComponent.h), [ScriptComponent.h](../KingdomEngine/include/KingdomEngine/Scene/ScriptComponent.h) |

O uso e as propriedades dos componentes estão detalhados em [Componentes](./components.md).

## Renderização

| Classe | Responsabilidade | Header |
| --- | --- | --- |
| `Renderer` | Configura o contexto OpenGL, framebuffer, versão e cor de limpeza. | [Renderer.h](../KingdomEngine/include/KingdomEngine/Renderer/Renderer.h) |
| `Sprite` | Desenha um quad texturizado. | [Sprite.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/Sprite.h) |
| `Shader` | Carrega e usa shaders OpenGL. | [Shader.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/Shader.h) |
| `Texture`, `TextureManager` | Representam texturas e centralizam seu carregamento/compartilhamento. | [Texture.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/Texture.h), [TextureManager.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/TextureManager.h) |
| `Framebuffer` | Gerencia o framebuffer usado pela engine para desenhar a cena. | [Framebuffer.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/Framebuffer.h) |
| `VAO`, `VBO`, `EBO` | Encapsulam os objetos OpenGL de vértices e índices usados para desenhar. | [VAO.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/VAO.h), [VBO.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/VBO.h), [EBO.h](../KingdomEngine/include/KingdomEngine/Renderer/OpenGL/EBO.h) |

## Interface ImGui

| Classe | Responsabilidade | Header |
| --- | --- | --- |
| `ImGuiManager` | Configura e controla o contexto ImGui, frames, tema, fontes e dockspace. | [ImGuiManager.h](../KingdomEngine/include/KingdomEngine/ImGui/ImGuiManager.h) |
| `ImWindow`, `ImWindowManager` | Classe base e registro/renderização das janelas do editor. | [ImWindow.h](../KingdomEngine/include/KingdomEngine/ImGui/ImWindow.h), [ImWindowManager.h](../KingdomEngine/include/KingdomEngine/ImGui/ImWindowManager.h) |
| `ImMenu`, `ImMenuManager` | Classe base e registro/renderização dos menus. | [ImMenu.h](../KingdomEngine/include/KingdomEngine/ImGui/ImMenu.h), [ImMenuManager.h](../KingdomEngine/include/KingdomEngine/ImGui/ImMenuManager.h) |
| `ImDialogBox` | Diálogo modal reutilizável. | [ImDialogBox.h](../KingdomEngine/include/KingdomEngine/ImGui/ImDialogBox.h) |
| `ImGuiTheme` | Armazena e aplica temas da interface. | [ImGuiTheme.h](../KingdomEngine/include/KingdomEngine/ImGui/ImGuiTheme.h) |

## Utilitários

| Classe | Responsabilidade | Header |
| --- | --- | --- |
| `File`, `Directory`, `OS` | Operações de arquivo, diretório e ambiente do sistema. | [File.h](../KingdomEngine/include/KingdomEngine/Core/IO/File.h), [Directory.h](../KingdomEngine/include/KingdomEngine/Core/IO/Directory.h), [OS.h](../KingdomEngine/include/KingdomEngine/Core/IO/OS.h) |
| `JSON` | Lê e modifica valores JSON usando RapidJSON. | [JSON.h](../KingdomEngine/include/KingdomEngine/Core/JSON.h) |
| `Dictionary` | Mapa de valores tipados (`int`, `double`, `string` ou `bool`). | [Dictionary.h](../KingdomEngine/include/KingdomEngine/Core/Dictionary.h) |
| `Color` | Representa uma cor usada pela engine. | [Color.h](../KingdomEngine/include/KingdomEngine/Core/Color.h) |
| `Font`, `FontManager` | Representam fontes e o registro/carregamento de fontes. | [Font.h](../KingdomEngine/include/KingdomEngine/Core/Font.h), [FontManager.h](../KingdomEngine/include/KingdomEngine/Core/FontManager.h) |
| `Log` | Fachada de logging utilizada pela engine. | [Log.h](../KingdomEngine/include/KingdomEngine/Core/Log.h) |

## Classes C++ e Lua

As classes C++ não são registradas como classes Lua. O único objeto Lua fornecido atualmente é um handle (userdata) de `GameObject`, com métodos específicos. Consulte [Lua API](./lua-api.md) para assinaturas e comportamento.