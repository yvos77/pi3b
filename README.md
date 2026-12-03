# Projeto Integrador 3B — Fases I e II

Projeto de análise de uma rede de consumo modelada como grafo bipartido
entre usuários e produtos.

## Autores

- Yuri Victor
- Pedro Arthur
- Danielly Luz
- Gabriel Vieira Braga

## Estrutura do projeto

- `src/` — implementação dos algoritmos em C
- `dados/` — dataset e subamostras
- `scripts/` — execução automatizada dos experimentos
- `resultados/` — CSVs e gráficos gerados
- `artigo/` — artigo da Fase I

## Requisitos

Para compilar e executar os experimentos:

- GCC
- GNU Make
- Python
- matplotlib

No Windows, o projeto foi testado utilizando MSYS2 UCRT64.

## Compilação

```bash
make
```

## Fase II

Os algoritmos são autorais em C. A Fase I mantém seus comandos e arquivos de
resultados. A Fase II grava exclusivamente na pasta `resultados/fase2/` por padrão.

```bash
./bin/pi3b dados lista projecao
./bin/pi3b dados lista agm
./bin/pi3b dados lista clique-exata
./bin/pi3b dados lista clique-gulosa
```

Clique sem opções usa o **critério oficial**: apenas usuários que compraram
exatamente dez produtos distintos, conectados quando suas cestas são idênticas.
Compras repetidas e ordem não alteram a cesta. Os elegíveis são renumerados e o
resultado apresenta seus IDs originais. Um resultado de tamanho 1 significa que
não existe grupo não trivial nesse grafo; grafo vazio retorna tamanho 0.

O modo **auxiliar por limiar** serve aos experimentos de complexidade e inclui
todos os usuários. Não é a resposta literal ao requisito de negócio:

```bash
./bin/pi3b dados lista clique-exata --limiar 10
./bin/pi3b dados lista clique-gulosa --limiar 3 --usuarios 500
./bin/pi3b dados lista agm --produtos 250
```

`--produtos N` seleciona os primeiros N produtos da projeção completa, preservando
os pesos; `--usuarios N` seleciona os primeiros N vértices do grafo de similaridade.
No modo oficial esses vértices são elegíveis e seus IDs originais são preservados.
São subgrafos induzidos determinísticos, não amostras aleatórias. Limites acima
do domínio são recusados. `lista` e `matriz` continuam disponíveis para a entrada.

Prim máximo usa O(V²) de tempo e O(V) de memória adicional, produzindo uma floresta
quando há componentes desconexas. A Clique exata usa backtracking com poda por
cardinalidade, tempo exponencial no pior caso e heap O(V²). A heurística gulosa
multi-início prioriza maior grau, usa tempo O(V³) e heap O(V); sempre retorna uma
clique válida, sem garantia de optimalidade.

## Experimentos e validação da Fase II

Em Bash/MSYS2 ou WSL, com GCC, Make, Python 3 e matplotlib:

```bash
make clean && make
bash scripts/validar_fase2.sh
bash scripts/rodar_fase2.sh
```

No Windows, se `python3` não estiver disponível, use `PYTHON=python` antes de
`bash scripts/...`. É possível chamar os scripts `.py` diretamente com Python.
O Device Guard pode bloquear executáveis novos: os scripts registram o erro e
não solicitam mudanças na segurança. No WSL, os executáveis precisam ser
recompilados como Linux; o `make clean && make` acima faz isso. Quando disponível,
a validação roda Valgrind com `--leak-check=full --show-leak-kinds=all` e falha em
erros de memória. Os testes C são compilados individualmente, sem `main.c`.

Para preparar as dependências Python isoladamente no WSL e repetir a validação:

```bash
cd /mnt/c/Users/danih/pi3b
python3 -m venv .venv-fase2
source .venv-fase2/bin/activate
python -m pip install matplotlib
make clean && make
PYTHON=python bash scripts/validar_fase2.sh
PYTHON=python bash scripts/rodar_fase2.sh
```

GCC, Make, Python com suporte a venv e Valgrind precisam estar instalados no WSL.
Os executáveis bloqueados no Windows podem ser conferidos diretamente após o
script de validação recompilá-los como Linux:

```bash
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=99 ./bin/teste_projecao
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=99 ./bin/teste_similaridade
```

Cada execução experimental cria uma pasta UTC nova em `resultados/fase2/`:

- AGM: 100, 250, 400 e 600 produtos.
- Clique oficial: grafo completo dos usuários elegíveis, exata e gulosa.
- Clique auxiliar: K = 10, 6, 3 e 1, para 50, 100, 250, 500, 1.000 e 1.500 usuários.
- Exata auxiliar: até 1.500 vértices em K=10 e K=6, 250 em K=3 e 100 em K=1.
- Cinco execuções por caso, primeira descartada como aquecimento; gráficos usam
  média e desvio-padrão das quatro restantes. Valores podem ser configurados
  com `--repeticoes` e `--aquecimento`.
- Limite externo de 20 segundos por processo, configurável com `--limite-segundos`.
  Timeout encerra somente aquele processo experimental; repetições restantes do
  mesmo caso exato são registradas como não executadas. Não há timeout interno
  que transforme uma solução parcial em resposta exata.

Os K auxiliares são níveis predefinidos de relaxamento, incluindo o limite de um
produto em comum. Não modificam o critério oficial nem o dataset. Casos omitidos
por protocolo, timeout ou bloqueio permanecem explícitos em `controle.csv`.

Arquivos por execução:

- `execucoes.csv`: medições e soluções produzidas pelo C, com IDs originais.
- `tempos.csv`: registro pela infraestrutura existente de `tempo.c`.
- `controle.csv`: caso, repetição, aquecimento, status, linha correspondente em
  `execucoes.csv`, log e motivo de não execução.
- `metadados.json`: plataforma, compilador, revisão, hashes dos dados/executável,
  parâmetros e definições de medição.
- `resumo.csv`: medições concluídas após descartar o aquecimento.
- `tempo_agm.png`, `tempo_clique.png`, `tamanho_clique.png`, `memoria_agm.png`
  e `memoria_clique.png`: gráficos das medições reais. Ausência de ponto não é zero.

O tempo do algoritmo exclui leitura e preparação do grafo; a preparação tem sua
própria coluna. Para `projecao`, a construção é o próprio algoritmo medido. Memória
é a estimativa da estrutura de entrada mais o pico de heap do algoritmo; exclui
o grafo bipartido original, preparação, pilha recursiva, custos do alocador e RSS.
Em colunas não aplicáveis usa-se -1. Densidade e isolados oficiais consideram
somente os elegíveis. Para regenerar os gráficos de uma execução:

```bash
python3 resultados/fase2/graficos.py --pasta resultados/fase2/PASTA_DA_EXECUCAO
```

O relatório `validacao_.../relatorio.json` registra testes, comandos, saídas,
análise estática e Valgrind, incluindo bloqueios do Windows. Nenhum script novo
sobrescreve os dados, o artigo ou os resultados da Fase I.

## Resultados locais incluídos

A pasta [execucao_local](resultados/fase2/execucao_local) contém 235 execuções C
concluídas e 35 execuções exatas omitidas pelos limites do protocolo. Nenhum caso
executado atingiu o timeout externo. A AGM completa confirmou 600 vértices,
20.781 arestas, uma componente, 599 arestas selecionadas e peso total **5.391**.

O grafo oficial possui 135 usuários elegíveis, zero arestas e Clique Máxima **1**:
não foi encontrado grupo não trivial de usuários com a mesma cesta de dez produtos.

| Caso | V | E | Clique exata | Clique gulosa | Exata (ms) | Gulosa (ms) |
|---|---:|---:|---:|---:|---:|---:|
| Oficial: exato 10 | 135 | 0 | 1 | 1 | 0,090200 | 0,007575 |
| Auxiliar: K=10 | 1.500 | 23 | 4 | 4 | 3,370050 | 1,155425 |
| Auxiliar: K=6 | 1.500 | 1.878 | 19 | 19 | 3,967725 | 1,380550 |
| Auxiliar: K=3 | 250 | 656 | 10 | 10 | 0,215725 | 0,087800 |
| Auxiliar: K=1 | 100 | 556 | 12 | 12 | 0,165325 | 0,042775 |

Tempos são médias após aquecimento no Windows local; dispersão e ambiente estão
registrados nos CSVs e metadados. Nos grafos auxiliares completos K=3 e K=1, somente
a heurística foi executada, encontrando respectivamente 39 e 94 vértices, sem
afirmação de optimalidade. As 215 soluções de Clique registradas foram verificadas
quanto a IDs únicos, elegibilidade e adjacência de todos os pares nas compras.

Na [validação local](resultados/fase2/validacao_local/relatorio.json), passaram os
testes de grafo ponderado, AGM, Clique e CLI. O Windows bloqueou `teste_projecao.exe`
e `teste_similaridade.exe` com WinError 4551; os comandos WSL acima permitem repetir
esses testes. A análise estática dos seis módulos da Fase II passou sem diagnósticos.
Valgrind não estava disponível no ambiente Windows.
