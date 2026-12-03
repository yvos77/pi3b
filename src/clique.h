#ifndef CLIQUE_H
#define CLIQUE_H

#include "similaridade.h"

typedef struct {
    int tamanho;
    int *vertices;                  /* Indices locais; use o mapa da similaridade. */
    unsigned long long estados;      /* Chamadas exploradas; satura em ULLONG_MAX. */
    double tempo_ms;
    long memoria_bytes;             /* Pico estimado do heap, sem o grafo de entrada. */
} ResultadoClique;

/* Backtracking exato com poda pelo numero de candidatos restantes.
 * Recebe um grafo simples nao direcionado valido e nao o modifica.
 * Grafo vazio produz tamanho zero; grafo nao vazio sem arestas produz um.
 * Tempo exponencial no pior caso; heap O(V^2) e pilha recursiva O(V).
 * Retorna NULL para entrada invalida, tamanho nao representavel ou falta de memoria. */
ResultadoClique *clique_maxima_exata(const GrafoSimilaridade *g);

/* Libera vertices e resultado. Aceita NULL. */
void clique_liberar(ResultadoClique *resultado);

#endif
