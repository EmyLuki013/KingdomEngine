# API Lua

## Estado atual

A engine **não exporta suas classes C++ como classes Lua**. O `ScriptComponent` registra somente um metatable para `GameObject` e entrega ao script um handle userdata chamado `self`. Portanto, não há acesso geral a `Scene`, componentes, renderer ou outras classes C++ por Lua.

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
| `self:set_active(value)` | Ativa ou desativa o GameObject. Use `true` ou `false`. |
| `self:find_object(name)` | Procura pelo nome na mesma cena e retorna outro handle ou `nil`. |

As funções `set_*` não retornam valor. Os setters de posição, rotação e escala atualizam a cena para que o editor reconheça as alterações.

## Input

A tabela global `Input` permite consultar o teclado durante `on_update`. Os nomes de tecla seguem os nomes de scancode aceitos pelo SDL, como `"a"`, `"space"`, `"left"` e `"left shift"`.

| Chamada | Resultado |
| --- | --- |
| `Input.key_down(key)` | `true` enquanto a tecla estiver mantida pressionada. |
| `Input.key_pressed(key)` | `true` somente no frame em que a tecla for pressionada. |
| `Input.key_released(key)` | `true` somente no frame em que a tecla for solta. |

As consultas de pressed/released registram transições SDL; eventos de repetição do teclado não geram novos presses. Uma tecla desconhecida causa um erro Lua com o nome do argumento. Ao perder o foco da janela, o estado de teclas mantidas é limpo.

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
    self:set_position(x, y, z)
end
```

Scripts não executam enquanto a cena está em edição. Inicie o jogo no editor com **Run (F5)** e encerre com **Stop (Shift+F5)**.
