#ifndef AGM_H
#define AGM_H

#include "grafo_ponderado.h"

typedef struct {
    int u;
    int v;
    int peso;
} ArestaAGM;

typedef struct {
    int n_vertices;
    int n_arestas;
    long long peso_total;
    ArestaAGM *arestas;    /* Apenas as primeiras n_arestas posicoes sao validas. */
    int n_componentes;     /* Inclui vertices isolados; zero para grafo vazio. */
} ResultadoAGM;

/* Prim para maximo sobre um GrafoPonderado valido, sem modificar o original.
 * Produz uma floresta geradora maxima, com n_arestas = n_vertices - n_componentes.
 * Para grafo conexo nao vazio, o resultado e uma arvore com n_vertices - 1 arestas.
 * Tempo O(V^2) e memoria adicional O(V), incluindo as arestas do resultado.
 * Retorna NULL para entrada invalida, falha de memoria ou overflow do peso total.
 * O chamador deve liberar o resultado com agm_liberar(). */
ResultadoAGM *agm_maxima(const GrafoPonderado *g);

/* Libera a lista de arestas e o resultado. Aceita NULL. */
void agm_liberar(ResultadoAGM *resultado);

#endif
