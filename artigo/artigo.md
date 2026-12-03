# Análise de Grafos Bipartidos em Redes de Consumo: Distância até Produtos de Nicho, Co-compra e Grupos de Consumidores

**Autores:** Yuri Victor, Pedro Arthur, Danielly Luz, Gabriel Vieira Braga  
**Instituição:** IESB 
**Disciplina:** Projeto Integrador 3B
**Ano:** 2026

## Resumo

Este trabalho apresenta a modelagem e a análise de uma rede de consumo por meio
de um grafo bipartido formado por usuários e produtos. O objetivo é investigar a
estrutura dessa rede, comparar diferentes formas de representação computacional
do grafo e medir a distância entre consumidores e produtos classificados como de
nicho extremo.

O grafo completo utilizado nos experimentos possui 2.100 vértices, sendo 1.500
usuários e 600 produtos, conectados por 11.107 arestas que representam relações
de compra. Foram implementados algoritmos para verificação de bipartição,
identificação de componentes conexos e cálculo da distância até produtos de
nicho. As execuções foram realizadas com representações por lista e por matriz de
adjacência em subamostras crescentes do conjunto de dados.

Os resultados mostram que a lista de adjacência apresentou menor consumo de
memória e, nas maiores amostras, menores tempos de execução. No grafo completo,
todos os 1.500 usuários alcançam algum produto de nicho em no máximo dois saltos
de consumo, sendo que 98,2% estão a no máximo um salto. Os resultados indicam
que, apesar da baixa densidade do grafo, produtos de nicho permanecem
estruturalmente próximos da maior parte dos consumidores.

Na segunda fase, o grafo bipartido foi projetado em uma rede produto-produto
ponderada, com 600 produtos e 20.781 arestas, na qual o peso indica quantos
usuários compraram os dois produtos. Sobre essa rede foi calculada a Árvore
Geradora Máxima pelo algoritmo de Prim, que no grafo completo selecionou 599
arestas com peso total de 5.391. Também foi construído um grafo de usuários para
a busca de Clique Máxima, com algoritmo exato e heurística gulosa. No critério
definido para o problema, usuários com exatamente dez produtos e cestas
idênticas, os 135 usuários elegíveis não formaram nenhuma aresta, e a Clique
Máxima tem tamanho 1. Nos 18 casos em que os dois algoritmos foram executados,
incluindo grafos auxiliares usados para estudar o desempenho, a heurística
encontrou uma clique do mesmo tamanho que a do algoritmo exato, com tempos
menores.

**Palavras-chave:** grafos bipartidos; busca em largura; redes de consumo;
produtos de nicho; projeção de grafos; árvore geradora máxima; clique máxima.

---

## 1. Introdução

Plataformas de comércio eletrônico podem ser interpretadas como redes nas quais
consumidores se relacionam com produtos por meio de compras. Essa estrutura pode
ser naturalmente modelada como um grafo bipartido, pois existem dois conjuntos
distintos de vértices: usuários e produtos. As arestas ligam elementos de
conjuntos diferentes e representam interações de consumo.

A modelagem por grafos permite investigar propriedades que não são facilmente
observadas analisando apenas tabelas de compras. É possível, por exemplo,
verificar a conectividade entre consumidores, identificar grupos de consumo,
avaliar a distância entre diferentes regiões da rede e estudar produtos de baixa
popularidade.

Neste trabalho, o interesse principal está nos chamados produtos de nicho
extremo. Esses produtos apresentam baixa popularidade e pertencem a segmentos
menos representados do catálogo. A pergunta que orienta a análise é: **quão
distante um consumidor está de um produto de nicho dentro da rede de consumo?**

Além da análise estrutural, o trabalho compara duas formas clássicas de
representação de grafos: lista de adjacência e matriz de adjacência. Essa
comparação é relevante porque o grafo analisado é esparso e, nesse tipo de
cenário, a escolha da estrutura de dados pode causar diferenças significativas
de memória e tempo de execução.

Os objetivos da primeira fase são, portanto: verificar computacionalmente a
natureza bipartida do grafo; analisar sua conectividade; calcular a distância dos
usuários até produtos de nicho; comparar o desempenho de lista e matriz de
adjacência; e avaliar o crescimento dos algoritmos em amostras progressivamente
maiores.

A segunda fase muda o foco da relação usuário-produto para as relações dentro de
cada partição. Do lado dos produtos, interessa saber quais itens costumam ser
comprados pelas mesmas pessoas, o que leva a uma rede de co-compra e à sua Árvore
Geradora Máxima. Do lado dos usuários, interessa saber se existem grupos de
consumidores com exatamente o mesmo comportamento de compra, problema modelado
como a busca de uma Clique Máxima. Nessa fase também são comparados um algoritmo
exato e uma heurística para a Clique, em tempo, memória e qualidade da solução.

---

## 2. Referencial Teórico

### 2.1 Grafos e grafos bipartidos

Um grafo pode ser representado por um conjunto de vértices e um conjunto de
arestas que conectam pares desses vértices. Em um grafo bipartido, o conjunto de
vértices pode ser separado em duas partições, de maneira que as arestas ocorram
somente entre vértices pertencentes a partições diferentes.

No contexto deste trabalho, uma partição contém usuários e a outra contém
produtos. Uma aresta entre um usuário e um produto indica uma compra. Dessa
forma, não existem relações usuário--usuário ou produto--produto.

Uma maneira de confirmar que um grafo é bipartido é realizar uma 2-coloração:
cada vértice recebe uma de duas cores, e vértices ligados por uma aresta devem
possuir cores diferentes. Caso seja encontrada uma aresta entre vértices de
mesma cor, o grafo não é bipartido.

### 2.2 Busca em largura

A Busca em Largura, ou BFS (*Breadth-First Search*), explora o grafo por níveis
de distância. Inicialmente são visitados os vértices de origem, depois seus
vizinhos diretos, em seguida os vizinhos ainda não visitados desses vértices, e
assim sucessivamente.

Essa característica faz da BFS uma técnica adequada para calcular menores
distâncias em grafos não ponderados. Neste projeto, ela é empregada tanto na
análise de componentes conexos quanto no cálculo da distância até produtos de
nicho.

Para calcular a proximidade ao nicho, os produtos classificados como nicho são
utilizados simultaneamente como origens da busca. Assim, para cada vértice do
grafo é obtida a menor distância até algum produto de nicho.

### 2.3 Lista e matriz de adjacência

Na lista de adjacência, cada vértice mantém uma relação apenas com seus vizinhos.
Essa estrutura tende a ser eficiente em grafos esparsos, pois armazena
principalmente as arestas existentes.

Na matriz de adjacência, por outro lado, é reservada uma posição para cada
possível par de vértices. A estrutura possibilita verificar diretamente a
existência de uma aresta, porém o espaço utilizado cresce com o quadrado do
número de vértices.

Como o conjunto analisado possui densidade relativamente baixa, a comparação
entre as duas representações permite observar experimentalmente o impacto dessa
diferença.

### 2.4 Projeção de um grafo bipartido

A projeção de um grafo bipartido sobre uma de suas partições gera um novo grafo
contendo somente os vértices dessa partição. Dois vértices são ligados na
projeção quando possuem pelo menos um vizinho em comum no grafo original.

Neste trabalho, a projeção é feita sobre os produtos. Dois produtos ficam
conectados quando foram comprados por pelo menos um mesmo usuário, e o peso da
aresta é o número de usuários que compraram os dois. O peso, portanto, mede a
força da co-compra: quanto maior, mais forte a relação entre os produtos. Ele não
representa distância nem custo.

### 2.5 Árvore Geradora Máxima

Uma árvore geradora de um grafo conexo é um subgrafo que contém todos os vértices
e não possui ciclos. Com V vértices, ela possui exatamente V - 1 arestas. Quando o
grafo não é conexo, obtém-se uma floresta geradora, com uma árvore para cada
componente.

A Árvore Geradora Máxima é a árvore geradora com a maior soma possível de pesos.
O algoritmo de Prim constrói essa árvore a partir de um vértice inicial,
acrescentando a cada passo a aresta de maior peso que liga a árvore a um vértice
ainda fora dela. Como na projeção um peso maior significa uma relação de
co-compra mais forte, a árvore máxima preserva as ligações mais fortes entre os
produtos usando o menor número possível de arestas.

### 2.6 Clique Máxima

Uma clique é um conjunto de vértices em que todos os pares são adjacentes entre
si. A Clique Máxima é a maior clique existente no grafo. Encontrá-la é um
problema NP-difícil, e não se conhece algoritmo que o resolva em tempo polinomial
no caso geral.

O algoritmo exato utilizado faz uma busca com retrocesso (*backtracking*) e
descarta ramos que não podem superar a melhor clique já encontrada, o que é
chamado de poda por cardinalidade. Mesmo com a poda, o tempo é exponencial no
pior caso. A heurística gulosa constrói cliques escolhendo primeiro os vértices de
maior grau, a partir de vários pontos de partida. Ela sempre retorna uma clique
válida, mas não garante que essa clique seja a maior do grafo.

---

## 3. Metodologia

### 3.1 Construção do conjunto de dados

O catálogo de origem contém 200.003 produtos de varejo eletrônico. O material
possui identificador, nome, categoria e valor dos produtos.

O catálogo original apresentava somente três categorias amplas: Comunicação,
Informática e Eletrônicos. Para aumentar a granularidade da análise, foram
extraídos dos nomes dos produtos 24 tipos, como Smartwatch, Roteador Wi-Fi,
Power Bank e Placa de Vídeo.

Essa transformação utiliza informação já contida no próprio nome do produto,
estruturando-a para permitir uma classificação mais detalhada.

A amostra final utilizada no grafo contém 600 produtos. A seleção não foi
uniforme: os tipos foram distribuídos seguindo uma lei de potência, produzindo
categorias maiores e menores. Essa decisão possibilita representar uma
distribuição mais desigual entre segmentos e, consequentemente, diferenciar
produtos comuns de produtos de nicho.

O processo utiliza semente aleatória fixa igual a 42, permitindo reproduzir o
mesmo conjunto de dados.

### 3.2 Estrutura do grafo

O grafo completo possui:

| Métrica | Valor |
|---|---:|
| Usuários | 1.500 |
| Produtos | 600 |
| Vértices | 2.100 |
| Arestas | 11.107 |
| Tipos de produto | 24 |
| Grau médio dos produtos | 18,5 |
| Grau máximo | 94 |
| Grau mínimo | 1 |
| Densidade | 1,23% |

Foram verificadas a inexistência de arestas duplicadas, índices inválidos,
arestas dentro da mesma partição e vértices isolados.

A densidade de 1,23% caracteriza o conjunto como um grafo esparso.

### 3.3 Classificação dos produtos

Os produtos são classificados utilizando uma combinação entre impopularidade e
raridade do tipo:

`score = 0,6 × impopularidade + 0,4 × raridade do tipo`

Ao final da classificação, os 600 produtos são distribuídos em:

| Classe | Produtos |
|---|---:|
| Nicho extremo | 30 |
| Padrão | 150 |
| Intermediário | 420 |

Os produtos de nicho possuem grau entre 1 e 10, enquanto produtos padrão possuem
grau entre 28 e 94. Assim, as classes extremas não se sobrepõem em relação ao
grau.

### 3.4 Subamostras

Para avaliar o crescimento do tempo e da memória foram utilizadas quatro
subamostras geradas por expansão em largura:

| Amostra | Usuários | Produtos | Vértices | Arestas |
|---|---:|---:|---:|---:|
| n100 | 46 | 60 | 106 | 215 |
| n500 | 360 | 145 | 505 | 1.902 |
| n1000 | 758 | 245 | 1.003 | 4.462 |
| n2000 | 1.441 | 559 | 2.000 | 10.830 |

A expansão em largura foi utilizada para preservar a vizinhança e a conectividade
local do grafo.

### 3.5 Protocolo experimental

Foram avaliados três algoritmos:

1. verificação de bipartição;
2. contagem de componentes conexos;
3. cálculo da distância até produtos de nicho.

Cada algoritmo foi executado sobre as quatro amostras e nas duas
representações, lista e matriz de adjacência.

Para cada configuração foram realizadas 10 execuções. As duas primeiras foram
descartadas como aquecimento e as oito restantes foram utilizadas para calcular
média e desvio-padrão.

O tempo foi medido com `CLOCK_MONOTONIC`, e a memória foi determinada a partir
da estrutura de representação utilizada pelo grafo.

### 3.6 Fase II: projeção produto-produto

A projeção foi construída a partir das compras do grafo completo. Para cada
usuário, todos os pares de produtos comprados por ele recebem uma unidade de
peso. Compras repetidas do mesmo produto pelo mesmo usuário não alteram o
resultado. A rede obtida possui 600 produtos e 20.781 arestas ponderadas, com
densidade de aproximadamente 11,6%.

### 3.7 Fase II: Árvore Geradora Máxima

A Árvore Geradora Máxima foi calculada com o algoritmo de Prim em sua versão de
custo O(V²) de tempo e O(V) de memória adicional. Quando o subgrafo analisado não
é conexo, o algoritmo produz uma floresta geradora.

Para avaliar o crescimento do tempo e da memória foram usados quatro tamanhos:
100, 250, 400 e 600 produtos. Cada tamanho corresponde ao subgrafo induzido pelos
primeiros N produtos da projeção completa, preservando os pesos originais. Os
subgrafos são determinísticos e não amostras aleatórias.

### 3.8 Fase II: grafo de usuários para a Clique

O critério oficial definido para o problema considera elegíveis apenas os
usuários que compraram exatamente dez produtos distintos. Dois usuários elegíveis
são conectados quando suas cestas de dez produtos são idênticas. A ordem das
compras e as compras repetidas não alteram a cesta. Nesse grafo, uma clique
representa um grupo de usuários com exatamente o mesmo comportamento de compra.

Para estudar o desempenho dos algoritmos foram criados também grafos auxiliares
por limiar. Neles participam todos os usuários, e dois usuários são conectados
quando compartilham pelo menos K produtos, com K igual a 10, 6, 3 e 1. Quanto
menor o K, mais denso o grafo. Esses grafos existem somente para a análise de
complexidade e não são a resposta ao problema de negócio. Foram usados os
subgrafos induzidos pelos primeiros 50, 100, 250, 500, 1.000 e 1.500 usuários.

Como o algoritmo exato tem custo exponencial, foram definidos antes dos
experimentos limites de tamanho para sua execução: até 1.500 vértices para K = 10
e K = 6, até 250 para K = 3 e até 100 para K = 1. Acima desses limites apenas a
heurística foi executada.

### 3.9 Fase II: protocolo experimental

Cada configuração foi executada cinco vezes. A primeira execução foi descartada
como aquecimento, e as quatro restantes foram usadas para calcular média e
desvio-padrão. Cada processo tinha um limite externo de 20 segundos.

O tempo registrado é apenas o do algoritmo, excluindo a leitura dos arquivos e a
preparação do grafo. A memória é uma estimativa da estrutura de entrada somada ao
pico de memória alocada pelo algoritmo; ela não corresponde à memória total do
processo.

Ao todo foram concluídas 235 medições. Outras 35 execuções exatas não foram
realizadas por estarem acima dos limites definidos no protocolo; elas aparecem
registradas como não executadas, e não como erro ou estouro de tempo. Nenhum
caso executado atingiu o limite de 20 segundos. As 215 soluções de Clique
produzidas foram conferidas quanto à validade dos identificadores e à
adjacência de todos os pares nas compras originais.

Os tempos da Fase II foram medidos em Windows 11, com GCC 16.2.0 e Python
3.14.4. Testes adicionais e a verificação de memória foram feitos depois em
ambiente Linux (WSL). Os tempos de ambientes diferentes não foram misturados nas
comparações.

---

## 4. Resultados e Discussão da Fase I

### 4.1 Verificação estrutural

O teste de 2-coloração confirmou que o grafo completo é bipartido. Foram
identificados 1.500 usuários e 600 produtos, sem divergências entre as
partições.

A análise de conectividade também retornou apenas um componente conexo. Portanto,
todos os vértices pertencem à mesma componente da rede analisada.

Esses resultados estão de acordo com as verificações realizadas durante a
construção do dataset.

### 4.2 Consumo de memória

A Figura 1 apresenta a memória utilizada pelas duas representações.

![Consumo de memória](../resultados/figuras/memoria.png)

**Figura 1 -- Consumo de memória das representações do grafo.**

Na amostra com 2.000 vértices, a lista utilizou 370.560 bytes, aproximadamente
361,9 KB, enquanto a matriz utilizou 4.008.000 bytes, aproximadamente 3.914 KB.

Portanto, nessa amostra, a matriz consumiu cerca de 10,8 vezes mais memória do
que a lista.

Esse comportamento se torna mais evidente conforme o número de vértices cresce.
Como o grafo é esparso, a lista armazena principalmente as relações que
efetivamente existem, enquanto a matriz reserva espaço para pares de vértices
mesmo quando não existe aresta entre eles.

### 4.3 Verificação de bipartição

A Figura 2 apresenta os tempos médios da verificação de bipartição.

![Tempo do algoritmo de bipartição](../resultados/figuras/tempo_bipartido.png)

**Figura 2 -- Tempo de execução da verificação de bipartição.**

Na amostra com 2.000 vértices, a média obtida com lista foi de 0,464 ms, enquanto
a matriz apresentou 2,185 ms.

Assim, nessa configuração, a matriz levou aproximadamente 4,7 vezes o tempo da
lista.

A diferença cresce nas maiores amostras, evidenciando a vantagem da lista para o
grafo esparso utilizado no experimento.

### 4.4 Componentes conexos

A Figura 3 apresenta os resultados do algoritmo de componentes conexos.

![Tempo de componentes conexos](../resultados/figuras/tempo_componentes.png)

**Figura 3 -- Tempo de execução da contagem de componentes.**

Para 2.000 vértices, a lista apresentou média de 0,347 ms, enquanto a matriz
apresentou 2,091 ms.

A matriz foi, portanto, aproximadamente seis vezes mais lenta nessa amostra.

O algoritmo encontrou um único componente conexo no grafo completo, mostrando
que todos os usuários e produtos analisados fazem parte de uma mesma estrutura
conectada.

### 4.5 Distância até produtos de nicho

A Figura 4 mostra o crescimento do tempo do algoritmo de distância até o nicho.

![Tempo do algoritmo de nicho](../resultados/figuras/tempo_nicho.png)

**Figura 4 -- Tempo de execução do cálculo de distância ao nicho.**

Na maior subamostra, o tempo médio foi de 1,245 ms com lista de adjacência e
2,958 ms com matriz.

Embora a diferença relativa seja menor do que nos outros dois algoritmos, a
lista também apresentou vantagem.

O resultado mais relevante para a pergunta de negócio é apresentado na Figura 5.

![Distribuição dos saltos](../resultados/figuras/saltos.png)

**Figura 5 -- Distribuição da distância até produtos de nicho no grafo completo.**

Entre os 1.500 usuários:

| Saltos de consumo | Usuários | Percentual |
|---|---:|---:|
| 0 | 108 | 7,2% |
| 1 | 1.365 | 91,0% |
| 2 | 27 | 1,8% |

Todos os usuários possuem caminho até algum produto de nicho. Além disso, 1.473
usuários, correspondentes a 98,2% do total, encontram-se a no máximo um salto de
consumo do nicho.

A média observada foi de aproximadamente 0,946 salto por usuário, e a maior
distância registrada foi de dois saltos.

Na métrica implementada, um valor igual a zero representa um usuário diretamente
adjacente a um produto de nicho. Um salto representa a necessidade de atravessar
uma relação intermediária de consumo, enquanto dois saltos representam uma
separação maior dentro da rede.

Os resultados mostram que produtos de nicho não estão estruturalmente isolados.
Embora possuam baixa popularidade individual, eles podem ser alcançados a partir
da grande maioria dos consumidores por poucos passos na rede.

Esse comportamento sugere que baixa popularidade não implica necessariamente
grande distância estrutural. Produtos pouco consumidos podem continuar próximos
de regiões densamente conectadas do grafo através dos consumidores que
compartilham produtos intermediários.

### 4.6 Comparação geral das representações

A Tabela a seguir resume os resultados da maior subamostra.

| Algoritmo | Lista (ms) | Matriz (ms) |
|---|---:|---:|
| Bipartição | 0,464 | 2,185 |
| Componentes | 0,347 | 2,091 |
| Nicho | 1,245 | 2,958 |

A lista apresentou menor tempo em todos os algoritmos analisados na amostra com
2.000 vértices.

A diferença de memória também foi expressiva: cerca de 361,9 KB para lista e
3.914 KB para matriz.

Esses resultados são coerentes com a estrutura esparsa do grafo. Para este
conjunto de dados, a lista de adjacência oferece uma relação mais favorável entre
uso de memória e tempo de execução.

---

## 5. Resultados e Discussão da Fase II

### 5.1 Projeção produto-produto

A projeção do grafo completo resultou em 600 produtos e 20.781 arestas
ponderadas. A densidade passou de 1,23% no grafo bipartido para cerca de 11,6% na
projeção. Esse aumento é esperado: um único usuário com dez produtos já gera 45
pares de produtos ligados entre si, e usuários diferentes que compram o mesmo par
reforçam o peso daquela aresta.

### 5.2 Árvore Geradora Máxima

A Tabela a seguir apresenta os resultados da AGM para os quatro tamanhos
avaliados.

| Produtos | Arestas do grafo | Componentes | Arestas da AGM | Peso total |
|---:|---:|---:|---:|---:|
| 100 | 580 | 3 | 97 | 451 |
| 250 | 3.966 | 3 | 247 | 1.895 |
| 400 | 9.513 | 2 | 398 | 3.351 |
| 600 | 20.781 | 1 | 599 | 5.391 |

Nos subgrafos de 100, 250 e 400 produtos existe mais de uma componente, e o
resultado é uma floresta geradora. Em todos os casos o número de arestas
selecionadas é igual ao número de vértices menos o número de componentes, como
esperado para uma floresta.

No grafo completo a projeção é conexa. A árvore liga os 600 produtos com
599 = 600 - 1 arestas e peso total de 5.391. Em média, cada aresta mantida na
árvore representa cerca de nove usuários em comum. Como foram escolhidas as
arestas de maior peso, a árvore funciona como um esqueleto das relações de
co-compra mais fortes do catálogo.

A Figura 6 apresenta o tempo do algoritmo de Prim.

![Tempo da AGM](../resultados/fase2/execucao_local/tempo_agm.png)

**Figura 6 -- Tempo de execução da Árvore Geradora Máxima.**

O tempo médio passou de 0,083 ms com 100 produtos para 1,206 ms com 600
produtos. A curva cresce mais rápido que o número de vértices, o que é compatível
com a implementação de custo O(V²).

![Memória da AGM](../resultados/fase2/execucao_local/memoria_agm.png)

**Figura 7 -- Memória estimada da Árvore Geradora Máxima.**

A memória estimada foi de 42.136 bytes para 100 produtos e de 1.452.636 bytes,
aproximadamente 1,4 MB, para 600 produtos. Esse crescimento acompanha
principalmente o aumento do número de arestas do grafo de entrada, que passa de
580 para 20.781.

### 5.3 Clique Máxima no critério oficial

No critério oficial foram encontrados 135 usuários que compraram exatamente dez
produtos distintos. Nenhum par desses usuários possui a mesma cesta, portanto o
grafo possui 135 vértices e nenhuma aresta. A Clique Máxima tem tamanho 1, tanto
no algoritmo exato quanto na heurística.

Esse resultado não indica falha do algoritmo nem falta de dados. O cálculo foi
feito normalmente sobre o grafo, e a resposta é que, no conjunto de dados
analisado, não existe nenhum grupo não trivial de usuários com exatamente a mesma
cesta de dez produtos. Considerando que o catálogo possui 600 produtos, a
quantidade de cestas diferentes de dez itens é muito grande, e a coincidência
exata entre consumidores é improvável.

Os tempos médios foram de 0,090 ms para o algoritmo exato e de 0,008 ms para a
heurística.

### 5.4 Clique Máxima nos grafos auxiliares

Os grafos auxiliares foram usados para observar o comportamento dos algoritmos em
grafos com arestas. A Tabela a seguir resume o maior caso em que o algoritmo
exato foi executado para cada limiar, junto com o caso oficial.

| Caso | V | E | Clique exata | Clique gulosa | Exata (ms) | Gulosa (ms) |
|---|---:|---:|---:|---:|---:|---:|
| Oficial: exato 10 | 135 | 0 | 1 | 1 | 0,090 | 0,008 |
| Auxiliar: K = 10 | 1.500 | 23 | 4 | 4 | 3,370 | 1,155 |
| Auxiliar: K = 6 | 1.500 | 1.878 | 19 | 19 | 3,968 | 1,381 |
| Auxiliar: K = 3 | 250 | 656 | 10 | 10 | 0,216 | 0,088 |
| Auxiliar: K = 1 | 100 | 556 | 12 | 12 | 0,165 | 0,043 |

![Tempo da Clique](../resultados/fase2/execucao_local/tempo_clique.png)

**Figura 8 -- Tempo de execução dos algoritmos de Clique.**

Em todos os 18 casos em que os dois algoritmos foram executados, a heurística
encontrou uma clique do mesmo tamanho que a solução exata. A heurística também
foi mais rápida em todos eles, de cerca de 1,8 a 23 vezes.

O custo do algoritmo exato aparece no número de estados explorados pela busca.
No limiar K = 6, por exemplo, foram explorados 2.062 estados com 1.000 usuários e
13.166 estados com 1.500 usuários. Foi por esse crescimento que o protocolo
limitou o tamanho dos grafos em que a busca exata seria executada nos limiares
mais densos.

![Tamanho da Clique](../resultados/fase2/execucao_local/tamanho_clique.png)

**Figura 9 -- Tamanho das cliques encontradas.**

Nos grafos auxiliares completos de 1.500 usuários com K = 3 e K = 1, apenas a
heurística foi executada, conforme o protocolo. Ela encontrou cliques de tamanho
39 e 94, respectivamente. Esses valores são cliques válidas, mas não podem ser
tratados como a Clique Máxima desses grafos, pois a solução exata não foi
calculada nesses casos.

![Memória da Clique](../resultados/fase2/execucao_local/memoria_clique.png)

**Figura 10 -- Memória estimada dos algoritmos de Clique.**

A memória também favoreceu a heurística. Com 1.500 usuários, a estimativa foi de
11.274.080 bytes, cerca de 10,8 MB, para o algoritmo exato, e de 2.274.080 bytes,
cerca de 2,2 MB, para a heurística. A diferença vem da estrutura auxiliar de
ordem O(V²) usada pela busca exata, enquanto a heurística usa memória adicional
O(V).

### 5.5 Testes e verificação

Os módulos da Fase II foram testados separadamente: grafo ponderado, projeção,
AGM, grafo de similaridade, Clique e interface de linha de comando. O teste da
Clique incluiu casos conhecidos e todos os 1.024 grafos possíveis de cinco
vértices, comparando as respostas do algoritmo exato e da heurística. A análise
estática dos módulos da Fase II não apontou problemas, e as verificações com
Valgrind no ambiente Linux não encontraram erros de memória.

Os valores principais também foram conferidos de forma independente a partir do
arquivo de compras: o número de arestas da projeção, os resultados da AGM nos
quatro tamanhos, os 135 usuários elegíveis sem cestas repetidas e o número de
arestas dos grafos auxiliares coincidiram com os produzidos pelo sistema.

---

## 6. Conclusão

Este trabalho modelou uma rede de consumo como um grafo bipartido entre usuários
e produtos e analisou propriedades estruturais e computacionais dessa
representação.

O grafo completo possui 2.100 vértices e 11.107 arestas, formando uma única
componente conexa e respeitando integralmente a separação entre usuários e
produtos.

A comparação entre lista e matriz de adjacência mostrou que a lista é mais
adequada para o conjunto analisado. Na maior subamostra, ela consumiu cerca de
10,8 vezes menos memória e apresentou menores tempos de execução nos três
algoritmos avaliados.

A análise de distância até produtos de nicho mostrou ainda que os itens menos
populares não estão distantes da rede principal de consumidores. Todos os 1.500
usuários alcançam algum produto de nicho em no máximo dois saltos de consumo e
98,2% estão a no máximo um salto.

Na segunda fase, a projeção produto-produto transformou as compras em uma rede de
co-compra com 600 produtos e 20.781 arestas ponderadas. A Árvore Geradora Máxima
dessa rede ligou todos os produtos com 599 arestas e peso total de 5.391,
mantendo apenas as relações de co-compra mais fortes. Essa estrutura pode servir
de base para agrupar produtos ou sugerir itens relacionados.

Na busca por grupos de consumidores idênticos, o critério oficial não encontrou
nenhum par de usuários com a mesma cesta de dez produtos, e a Clique Máxima tem
tamanho 1. O resultado mostra que, neste conjunto de dados, comportamentos de
compra exatamente iguais não ocorrem, mesmo entre usuários com a mesma
quantidade de produtos.

Nos casos comparados, a heurística gulosa encontrou cliques do mesmo tamanho
que as do algoritmo exato, gastando menos tempo e menos memória. Ainda assim, ela não oferece garantia de optimalidade, e por isso as
cliques de tamanho 39 e 94 encontradas nos grafos mais densos são tratadas
apenas como soluções válidas.

Assim, os resultados indicam que a modelagem por grafos permite observar não
apenas a popularidade direta dos produtos, mas também sua posição relativa na
estrutura de consumo e as relações de co-compra entre eles. Essa perspectiva pode
ser útil em estudos futuros sobre recomendação, descoberta de produtos e
identificação de padrões de consumo.

Como trabalhos futuros, podem ser avaliados conjuntos maiores, diferentes
critérios de classificação de nicho, critérios de similaridade entre usuários
menos rígidos que a cesta idêntica e outras métricas de grafos, como
centralidade, comunidades e caminhos entre grupos específicos de consumidores.

---

## Referências

CORMEN, T. H.; LEISERSON, C. E.; RIVEST, R. L.; STEIN, C.
**Introduction to Algorithms**. 3. ed. Cambridge: MIT Press, 2009.

SZWARCFITER, J. L.
**Grafos e Algoritmos Computacionais**. 2. ed. Rio de Janeiro: Campus, 1986.

GOODRICH, M. T.; TAMASSIA, R.; GOLDWASSER, M. H.
**Data Structures and Algorithms in Python**. Hoboken: Wiley, 2013.

Os dados, códigos, resultados experimentais e figuras utilizados neste trabalho
estão disponíveis no repositório do projeto.