<!-- markdownlint-disable MD013 -->

# Translate RMG

Aplicativo de desktop para ler livros técnicos em outras línguas. Traduz um
trecho selecionado, um texto colado ou a página de um PDF, aplica um glossário
de engenharia elétrica, guarda tudo no histórico e exporta a tradução como nota
do Obsidian. Segue o tema e o idioma do Omarchy ao vivo.

## O que ele faz

- Traduz texto digitado, colado ou vindo da seleção primária do Wayland.
- Abre PDFs pelo seletor do sistema (xdg-desktop-portal), navega por página e
  extrai o texto para traduzir.
- Aplica um glossário técnico em Markdown, trocando cada termo por um marcador
  antes de enviar ao tradutor. O termo não é parafraseado.
- Guarda cada tradução em SQLite, o que serve de cache e de histórico com busca
  e favoritos.
- Exporta original, tradução e termos usados para uma nota no vault do Obsidian.
- Segue o tema do Omarchy (cor de destaque e arredondamento do Hyprland) e o
  idioma escolhido em Setup > Language.
- Funciona também como comando de terminal (`--texto`, `--arquivo` ou entrada
  padrão), sem abrir janela.

## Como funciona

```text
seleção / editor / página do PDF
              │
              ▼
   glossário: termos viram [[n]]
              │
              ▼
      cache SQLite? ── sim ──► resultado antigo
              │ não
              ▼
  Google Translate em blocos de até 4500 caracteres
              │
              ▼
  glossário: marcadores viram a tradução escolhida
              │
              ▼
     histórico ──► nota do Obsidian
```

O serviço usado é o mesmo endpoint público do `googletrans`: não precisa de
chave, mas é não oficial e depende de internet. O cache faz a segunda leitura do
mesmo trecho custar zero requisição.

## Requisitos

Omarchy ou Arch Linux com os pacotes:

```text
qt6-base qt6-declarative qt6-wayland poppler-qt6
xdg-desktop-portal wl-clipboard xdg-utils
gcc make pkgconf
```

O `qmake6`, o compilador e os módulos Qt já vêm no Omarchy. O `xdg-desktop-portal`
precisa de um backend instalado (`xdg-desktop-portal-hyprland` no Omarchy) para
o seletor de PDFs abrir.

## Compilar e executar

```bash
cd ~/Documents/AREA_51/OpenCode/translate-rmg
./bin/build
./build/translate-rmg
```

Para instalar **só para o seu usuário** e criar o atalho no menu de
aplicativos, sem `sudo`:

```bash
./bin/install-user
```

Isso copia o binário para `~/.local/bin/translate-rmg`, o ícone para
`~/.local/share/icons/hicolor/scalable/apps/` e a entrada para
`~/.local/share/applications/translate-rmg.desktop`. O app passa a aparecer no
menu (busque por "Translate RMG") e pode ser aberto pelo terminal com
`translate-rmg`.

Para instalar no sistema inteiro (binário em `/usr/bin/translate-rmg`, ícone e
entrada em `/usr/share`):

```bash
./bin/install
```

O `bin/install` compila e chama `makepkg -fsi`; ele pede a senha do `sudo`.

## Atalho global no Hyprland

Com o app instalado, adicione uma linha ao arquivo de atalhos do Omarchy
(`~/.config/hypr/bindings.conf`) e recarregue o Hyprland:

```text
bind = SUPER, T, exec, translate-rmg --selecao
```

```bash
hyprctl reload
```

Depois disso: selecione um trecho no PDF ou no navegador, aperte `SUPER + T` e a
janela abre já com o texto e a tradução. O `--selecao` lê a seleção primária do
Wayland (`wl-paste --primary`) e, se ela estiver vazia, a área de transferência.

## Usando a janela

| Atalho          | O que faz                                        |
| --------------- | ------------------------------------------------ |
| `Ctrl+Enter`    | traduz o texto do editor                         |
| `Ctrl+O`        | abre um PDF e usa a página atual                 |
| `Ctrl+Shift+O`  | o mesmo atalho de abrir PDF (alternativo)        |
| `Ctrl+H`        | abre o histórico, a busca e os favoritos         |
| `Ctrl+Shift+C`  | copia a tradução                                 |
| `Ctrl+S`        | salva a tradução como nota no Obsidian           |
| `Ctrl+L`        | limpa o editor e o resultado                     |
| `F1`            | mostra a ajuda                                   |
| `Ctrl+Q`        | fecha o app                                      |

Os dois seletores de idioma no topo funcionam o tempo todo: `De` aceita
`Detectar automaticamente`, `Para` não. O botão `⇄` troca os dois. Origem e
destino iguais são recusados com aviso na barra de status.

### PDF

`Ctrl+O` (ou `Ctrl+Shift+O`, ou o botão `Abrir PDF`) abre o seletor do sistema.
Depois de abrir, o cabeçalho
do editor mostra `página atual / total`, com setas para navegar. O botão
`Usar página` copia o texto extraído para o editor e traduz na hora.

Páginas escaneadas, sem camada de texto, não têm o que extrair: o app avisa e
não faz OCR.

## Glossário

Na primeira execução o app cria o arquivo:

```text
~/Documents/Obsidian Vault/Glossário - Engenharia Elétrica.md
```

É uma tabela Markdown comum, editável no Obsidian:

```markdown
| Inglês         | Português           |
| -------------- | ------------------- |
| power factor   | fator de potência   |
| reluctance     | relutância          |
| buck converter | conversor abaixador |
```

Cada termo é trocado por um marcador `[[n]]` antes de ir para o tradutor e
devolvido com a tradução da tabela. Isso impede que "power factor" vire "fator
de força" ou "reluctance" vire "relutância" por acaso — ou deixe de ser
traduzido.

O rodapé mostra `Glossário: N termos`; clicar abre o arquivo no editor padrão, e
o botão `↻` ao lado relê o arquivo sem reiniciar o app.

A tabela vale para traduções **para português**. Em outros destinos, os termos
são preservados em inglês para não misturar idiomas na frase.

## Histórico e cache

O banco fica em:

```text
~/.local/share/translate-rmg/historico.db
```

Cada linha guarda o texto original, a tradução, o idioma detectado, a data de
uso e o favorito. O painel de histórico (`Ctrl+H`) busca nos dois textos e filtra
por favoritos. Clicar em uma entrada reabre o par no editor e no painel de
tradução.

Quem usava a versão anterior, chamada Academify Tradutor, não perde nada: na
primeira execução com o nome novo o app copia o banco antigo
(`~/.local/share/academify-tradutor/historico.db`) para o caminho acima.

Antes de qualquer requisição o app procura o texto exato no banco. Se encontrar,
mostra o resultado com o selo `cache` e não chama o Google.

## Exportar para o Obsidian

O botão `Salvar no Obsidian` cria uma nota em:

```text
~/Documents/Obsidian Vault/Traduções/<título>.md
```

O título vem da primeira linha do original (ou do campo passado ao backend). Se
o nome já existir, o app cria `título 2.md`, `título 3.md` e assim por diante,
sem sobrescrever nada. A nota tem frontmatter (`titulo`, `idiomas`, `detectado`,
`criado`, `fonte`), o original em citação, a tradução e a lista dos termos do
glossário que apareceram no trecho.

## Linha de comando

Com um texto:

```bash
translate-rmg --texto "The power factor of the induction motor is low."
```

Lendo da entrada padrão (o app detecta que a entrada está recebendo um texto e
imprime o resultado em vez de abrir a janela):

```bash
echo "The rotor speed depends on the slip." | translate-rmg --origem en --destino pt
```

Traduzindo um arquivo de texto:

```bash
translate-rmg --arquivo trecho.txt --saida trecho_pt.txt
```

Opções: `--texto`, `--arquivo`, `--origem` (padrão `auto`), `--destino` (padrão
`pt`), `--saida` e `--selecao`. `--help` mostra a lista completa.

## Testes

```bash
./bin/test
```

Os testes cobrem o glossário (máscara, desmáscara, caso, termo maior primeiro), a
divisão em blocos e parágrafos, o parser das duas formas de resposta do Google,
o banco (cache, histórico, favoritos), o tema, os catálogos de idioma e a
extração de PDF. Os testes que dependem de rede ou de um PDF de exemplo ficam
desligados por padrão:

```bash
TRANSLATE_RMG_ONLINE=1 ./bin/test
TRANSLATE_RMG_PDF="/caminho/arquivo.pdf" ./bin/test
```

## Estrutura do projeto

| Arquivo                      | Papel                                                         |
| ---------------------------- | ------------------------------------------------------------- |
| `src/main.cpp`               | Janela, atalho de seleção e modo de linha de comando.         |
| `src/backend.h/.cpp`         | Estado, fila de tradução, cache, histórico, PDF e exportação. |
| `src/glossary.h/.cpp`        | Leitura da tabela Markdown e máscara/desmáscara dos termos.   |
| `src/database.h/.cpp`        | SQLite: cache, histórico, busca e favoritos.                  |
| `src/googletranslate.h/.cpp` | URL, corpo, parser da resposta e divisão em blocos.           |
| `src/filepicker.h/.cpp`      | Seletor de PDF via xdg-desktop-portal.                        |
| `src/theme.h/.cpp`           | Cor de destaque e arredondamento do Omarchy/Hyprland.         |
| `src/translator.h/.cpp`      | Catálogos JSON e plural, seguindo o idioma do Omarchy.        |
| `src/Main.qml`               | A janela inteira: editor, resultado, histórico e ajuda.       |
| `src/i18n/en.json`           | Textos da interface em inglês (a origem é o português).       |
| `tests/`                     | Testes do Qt Test.                                            |
| `pkgbuild/`                  | PKGBUILD, ícone e arquivo `.desktop`.                         |
| `bin/`                       | `build`, `test`, `install` e `install-user`.                  |

## Limites conhecidos

- O endpoint do Google é não oficial: pode mudar, limitar ou bloquear sem aviso.
  O cache e o histórico continuam funcionando offline.
- Cada bloco é traduzido isolado, então um pronome no começo de um bloco pode
  perder a referência do bloco anterior.
- A divisão corta em `.`, `!` e `?`. Textos sem essa pontuação caem no corte por
  palavras.
- O glossário é inglês → português; traduções para outros idiomas preservam o
  termo em inglês.
- Páginas de PDF sem texto (digitalizadas) precisam de OCR, que ainda não existe.
- O vault é procurado em `~/Documents/Obsidian Vault` e, se não existir, em
  `~/Obsidian Vault`.
- O histórico cresce sem limite; ainda não há botão para apagar entradas antigas.

## Ideias para a próxima versão

- OCR de páginas escaneadas com `tesseract`.
- Glossário nos dois sentidos e por par de idiomas.
- Exportar também para Anki, com o termo e a tradução em cartões.
- Motor offline (Argos/OPUS-MT) como alternativa quando não houver internet.
- Limpeza e exportação do histórico.

## Licença

MIT. Partes do tema, do tradutor de interface e do seletor de arquivos derivam
do Omacut, de David Heinemeier Hansson, também sob MIT. Veja `LICENSE`.
