#ifndef SIMILARIDADE_H
#define SIMILARIDADE_H

#include "grafo.h"

typedef enum {
    SIMILARIDADE_LIMIAR,
    SIMILARIDADE_EXATA_10
} CriterioSimilaridade;

/* Grafo nao ponderado, nao direcionado e sem lacos, apenas de usuarios.
 * A matriz contigua n x n e simetrica e contem somente valores 0 ou 1. */
typedef struct {
    int n;          /* Vertices locais: todos no limiar; so elegiveis no exato. */
    long m;         /* Quantidade de arestas distintas. */
    int k;          /* Limiar configurado; vale 10 no modo exato. */
    char *matriz;
    CriterioSimilaridade criterio;
    int *usuarios_originais; /* Mapa local -> original; NULL indica identidade. */
} GrafoSimilaridade;

/* Os construtores recebem LISTA ou MATRIZ e preservam o original. Retornam NULL
 * para entrada invalida, falha de memoria ou overflow. Libere o resultado com
 * similaridade_liberar(). */

/* Requisito oficial: inclui somente usuarios com exatamente 10 produtos
 * distintos. Cria uma aresta se as duas cestas forem identicas, independente
 * da ordem ou de compras repetidas. Renumera os elegiveis em ordem crescente
 * do ID original; consulte similaridade_usuario_original() para recuperar IDs.
 * A densidade e os isolados referem-se somente aos usuarios elegiveis. */
GrafoSimilaridade *construir_similaridade_exata_10(const Grafo *g);

/* Experimento auxiliar: inclui todos os usuarios e exige k > 0.
 * Cria u--v quando compartilham pelo menos k produtos distintos.
 * Os indices locais coincidem com os IDs originais. Nao ajusta k. */
GrafoSimilaridade *construir_similaridade_limiar(const Grafo *g, int k);

/* Compatibilidade com a interface anterior: equivale ao modo auxiliar limiar. */
GrafoSimilaridade *construir_similaridade(const Grafo *g, int k);

/* Retorna o ID original; -1 para g == NULL ou indice local invalido. */
int similaridade_usuario_original(const GrafoSimilaridade *g, int u);

/* Aceita NULL. */
void similaridade_liberar(GrafoSimilaridade *g);

/* Retorna 0 ou 1; -1 para g == NULL ou indices invalidos. */
int similaridade_tem_aresta(const GrafoSimilaridade *g, int u, int v);

/* Retorna o grau; -1 para g == NULL ou indice invalido. */
int similaridade_grau(const GrafoSimilaridade *g, int u);

/* Retorna 2*m/(n*(n-1)); zero para g == NULL ou n < 2. */
double similaridade_densidade(const GrafoSimilaridade *g);

#endif
