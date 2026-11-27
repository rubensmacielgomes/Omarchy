# Apps do Omarchy

Aplicativos de desktop feitos para rodar no Omarchy. Cada pasta é
independente: tem README, licença, fontes e scripts de build.

## Aplicativos

- [megasena](megasena/README.md): gera jogos da Mega-Sena e instala
  um atalho no menu de aplicativos.
- [currency-converter](currency-converter/README.md): converte moedas
  com taxas públicas e segue o tema do sistema.
- [translate-rmg](translate-rmg/README.md): traduz textos e PDFs com
  glossário técnico e exporta notas para o Obsidian.

## Como compilar

Cada app usa `qmake6` e traz um script `bin/build`.

```bash
cd apps/megasena
./bin/build
```

O script `bin/install` instala o app no sistema usando o PKGBUILD.

## Licenças

Cada aplicativo mantém sua própria licença MIT.
