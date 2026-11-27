# Omarchy — laboratório e ambiente

Rascunho de README para `rubensmacielgomes/Omarchy`.

> **Escopo:** experimentos, ambiente e configurações. Para cálculos
> elétricos estruturados, veja o repositório `Python`.

## Visão geral

Espaço para experimentos locais, configuração do ambiente e
scripts de estudo feitos no Omarchy.

## Conteúdo atual

- `if_else.py` e `src/Projetos/`: exercícios básicos de Python.
- `laboratorio/test_lab/`: espaço de testes com `direnv`.
- `src/Teaching/`: exemplos de sensores biomédicos e matemática.
- `src/Eng_Eletrica/`: cálculos e filtros de sinal.
- `src/Eng_Eletrica/Calculo_Eletrico/`: calculadora de carga
  residencial segundo a NBR 5410.
- `apps/`: aplicativos de desktop feitos para o Omarchy.

## Apps

- `apps/megasena`: gerador de jogos da Mega-Sena em Qt Quick.
- `apps/currency-converter`: conversor de moedas em Qt Quick.
- `apps/translate-rmg`: tradutor com glossário técnico, PDF e Obsidian.

Cada app tem README, licença e scripts de build próprios.

## Como executar

Requer Python 3.14 ou superior e, opcionalmente, `uv`.

```bash
uv sync
uv run python src/Eng_Eletrica/ley_ohm.py
uv run python src/Eng_Eletrica/filtro_sinal.py
```

Para a calculadora de carga, execute dentro da pasta do módulo:

```bash
cd src/Eng_Eletrica/Calculo_Eletrico
python main.py
python -m unittest test_calculo.py
```

## Pendências

- `pyproject.toml` usa o nome `gemini` e descrição genérica.
- `requires-python` diz `>=3.14`, mas o Pyright usa `3.10`.
- O workspace aponta para `laboratorio/test_lab` com espaços extras.
- O README do módulo `Calculo_Eletrico` está vazio.
- Remover a duplicação com o repositório `Python`.

## Licença

A definir (sugestão: MIT para o código original).
