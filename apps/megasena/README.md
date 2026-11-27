# Mega-Sena — app gráfico

![Tela do app megasena com o resultado e os jogos](screenshot.png)

App desktop nativo do Omarchy que consulta o resultado da Mega-Sena na API da
Caixa e confere jogos editáveis. É a versão gráfica do script
`~/Documents/AREA_51/Loterias/megasena.py`.

## O que o app faz

- Consulta `https://servicebus2.caixa.gov.br/portaldeloterias/api/megasena`.
- Mostra concurso, data, dezenas sorteadas, rateios de 6, 5 e 4 acertos e o
  prêmio estimado para o próximo concurso.
- Começa com os 7 jogos do script original e compara cada aposta com as dezenas
  sorteadas, mostrando a quantidade e quais dezenas foram acertadas.
- Permite editar as dezenas, adicionar novos jogos e remover os que não quiser.
- Salva em `~/.local/state/megasena/jogos.json` e restaura os valores originais.
- Segue o tema do Omarchy (acento e arredondamento) e o idioma escolhido no
  Setup > Language.

## Como executar

```bash
cd ~/Work/megasena
./bin/build
./build/megasena
```

Para abrir pelo launcher (`Super+Space`), instale para o usuário atual, sem
precisar de root:

```bash
./bin/install-user
```

O script copia o binário para `~/.local/bin`, o `.desktop` para
`~/.local/share/applications` e o ícone para
`~/.local/share/icons/hicolor/scalable/apps`. Com senha de root, também é
possível instalar o pacote sistêmico:

```bash
./bin/install
```

## Interface

| Elemento            | Função                                           |
| ------------------- | ------------------------------------------------ |
| Consultar resultado | Busca o resultado e atualiza a conferência       |
| Salvar jogos        | Valida e grava todas as apostas de forma atômica |
| Restaurar padrão    | Volta aos 7 jogos originais (confirmação)        |
| Dezenas sorteadas   | Bolas 10% maiores com as 6 dezenas               |
| Seus jogos          | Linhas editáveis com os acertos de cada aposta   |
| Adicionar jogo      | Cria uma nova aposta em branco                   |
| Remover jogo        | Exclui uma aposta (confirmação)                  |
| Ajuda               | Abre o overlay com os atalhos                    |

## Atalhos

| Tecla                     | Ação                                  |
| ------------------------- | ------------------------------------- |
| `Espaço`                  | Consultar resultado                   |
| `Ctrl+S`                  | Salvar jogos                          |
| `?`                       | Mostrar/ocultar ajuda                 |
| `Q`                       | Sair (confirma alterações não salvas) |
| `Ctrl+Z` / `Ctrl+Shift+Z` | Desfazer/refazer nos campos           |

## Arquitetura

| Arquivo                    | Papel                                 |
| -------------------------- | ------------------------------------- |
| `src/backend.{h,cpp}`      | Rede, JSON, acertos e persistência    |
| `src/theme.{h,cpp}`        | Acento e arredondamento via `hyprctl` |
| `src/translator.{h,cpp}`   | Idioma, plurais e formatação          |
| `src/Main.qml`             | Janela, layout, botões e atalhos      |
| `src/i18n/*.json`          | Catálogos `en`, `pt` e `pt-BR`        |
| `src/main.cpp`             | Entrada da GUI e da CLI               |
| `tests/megasena_tests.cpp` | Testes de backend, tema e tradução    |
| `pkgbuild/`                | PKGBUILD, `.desktop` e ícone          |

O C++ cuida de tudo que pode falhar (rede, arquivo, parsing) e expõe estados
como `Q_PROPERTY` e ações como `Q_INVOKABLE`. O QML só desenha a janela e
encaminha as interações. O número de jogos é dinâmico: o QML usa
`backend.quantidadeJogos` como modelo do `Repeater`, e o backend grava quantas
apostas existirem.

## Comandos headless

Os comandos abaixo não abrem janela, imprimem JSON e saem com `0` em sucesso ou
`1` em erro (a mensagem vai para a saída de erro):

```bash
./build/megasena consultar --json
./build/megasena jogos --json
./build/megasena skill install
```

`consultar` traz o resultado e a conferência dos jogos salvos; `jogos` lista as
apostas atuais; `skill install` instala uma skill curta em
`~/.agents/skills/megasena/SKILL.md` para agentes usarem a CLI.

## Testes e build

```bash
./bin/build
./bin/test
```

Os 16 testes cobrem normalização e validação das dezenas, contagem de acertos,
adição/remoção de jogos, lista vazia, persistência, restauração, tema,
arredondamento e traduções.

## Configuração

- **Jogos:** edite na janela e clique em *Salvar jogos*. Use *Adicionar jogo*
  para criar novas apostas e o `×` de cada linha para remover. O arquivo fica em
  `~/.local/state/megasena/jogos.json` e é gravado com `QSaveFile`.
- **Idioma:** o app lê `~/.config/omarchy/language` e reage a mudanças sem
  reiniciar. Sem Omarchy, usa inglês.
- **Tema:** o acento vem de
  `~/.local/state/omarchy/current/theme/colors.toml` (padrão `#FFD60A`).
- **Rede:** como no script original, erros de certificado do domínio da Caixa
  são ignorados para manter a consulta funcionando.
