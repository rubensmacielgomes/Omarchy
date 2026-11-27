# cambio — conversor de moedas

Aplicativo de desktop para converter valores entre moedas usando taxas públicas
online.
Segue o padrão dos apps do Omarchy: uma janela, uma função, tema e idioma do sistema,
e atalho no menu de aplicativos.

## O que faz

- Busca as taxas da API pública `open.er-api.com` (base USD) ao abrir e sob demanda.
- Oferece todas as moedas publicadas pela API (166 no momento da escrita).
- Converte qualquer par com um único pedido: `valor / taxa_de_origem * taxa_de_destino`.
- Inverte moedas, copia o resultado e atualiza as taxas.
- Segue o accent do tema Omarchy e o idioma configurado em Setup > Language
  (inglês e português do Brasil incluídos).

## Requisitos

- Qt 6 (`qt6-base`, `qt6-declarative`, `qt6-svg`), `make`, `g++`.
- `qmake6` disponível no PATH.
- Internet para obter as taxas.
- Opcional: `makepkg` se quiser instalar como pacote Arch.

## Como compilar e executar

```bash
cd ~/Work/cambio
bin/build
./build/cambio
```

## Como testar

```bash
cd ~/Work/cambio
bin/test
```

## Como instalar (cria o atalho no menu)

```bash
cd ~/Work/cambio
bin/install
```

O pacote instala:

| Arquivo | Destino |
| --- | --- |
| `build/cambio` | `/usr/bin/cambio` |
| `cambio.desktop` | `/usr/share/applications/cambio.desktop` |
| `cambio.svg` | `/usr/share/icons/hicolor/scalable/apps/cambio.svg` |

Depois disso, abra o menu de aplicativos e procure por "Currency Converter".
O atalho também aparece em buscadores como o `rofi`/`wofi` e pode ser fixado
na barra ou no dock.

Alternativamente, sem virar pacote, copie os arquivos para o seu usuário:

```bash
cp build/cambio ~/.local/bin/cambio
cp cambio.desktop ~/.local/share/applications/cambio.desktop
cp cambio.svg ~/.local/share/icons/hicolor/scalable/apps/cambio.svg
chmod +x ~/.local/bin/cambio
update-desktop-database ~/.local/share/applications
```

## Atalhos dentro do app

| Tecla | Ação |
| --- | --- |
| `Espaço` | Inverter as moedas |
| `Ctrl+R` | Atualizar as taxas |
| `Enter` | Copiar o resultado |
| `?` | Mostrar/ocultar a ajuda |
| `Esc` | Fechar a ajuda |
| `Q` | Sair |

## Estrutura

| Caminho | Função |
| --- | --- |
| `src/main.cpp` | Inicializa Qt, tema, idioma e a janela QML |
| `src/backend.cpp` | Busca, interpreta e converte as taxas |
| `src/theme.cpp` | acompanha o accent e o arredondamento do Hyprland |
| `src/translator.cpp` | acompanha o idioma do Omarchy e traduz textos |
| `src/Main.qml` | interface e atalhos de teclado |
| `src/i18n/*.json` | catálogos de idioma |
| `tests/` | testes unitários com Qt Test |
| `pkgbuild/PKGBUILD` | pacote Arch que instala binário, launcher e ícone |

## Observações

- A conversão usa taxas relativas ao USD; nenhuma taxa é calculada localmente.
- Valores inválidos mostram `—` em vez de um número errado.
- Se a internet falhar, a última taxa carregada permanece na memória apenas
  enquanto o app está aberto; ao reiniciar sem conexão será preciso tentar de novo.
