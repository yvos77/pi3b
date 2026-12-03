#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include "grafo_ponderado.h"

static int indices_validos(const GrafoPonderado *g, int u, int v) {
    return g != NULL && u >= 0 && v >= 0 && u < g->n && v < g->n;
}

GrafoPonderado *grafo_ponderado_criar(int n) {
    if (n < 0) {
        return NULL;
    }

    size_t dimensao = (size_t)n;

    if (dimensao != 0 && dimensao > SIZE_MAX / dimensao) {
        return NULL;
    }

    size_t quantidade = dimensao * dimensao;

    /* Reserva tambem espaco na estimativa para a propria estrutura. */
    if (quantidade > (SIZE_MAX - sizeof(GrafoPonderado)) / sizeof(int)) {
        return NULL;
    }

    size_t bytes = quantidade * sizeof(int);

    /* A estimativa de memoria da interface precisa ser representavel em long. */
    if ((uintmax_t)(sizeof(GrafoPonderado) + bytes) > (uintmax_t)LONG_MAX) {
        return NULL;
    }

    GrafoPonderado *g = malloc(sizeof(GrafoPonderado));

    if (g == NULL) {
        return NULL;
    }

    g->n = n;
    g->m = 0;
    g->pesos = NULL;

    if (quantidade > 0) {
        g->pesos = calloc(quantidade, sizeof(int));

        if (g->pesos == NULL) {
            free(g);
            return NULL;
        }
    }

    return g;
}

void grafo_ponderado_liberar(GrafoPonderado *g) {
    if (g == NULL) {
        return;
    }

    free(g->pesos);
    free(g);
}

int grafo_ponderado_incrementar_peso(GrafoPonderado *g, int u, int v,
                                    int incremento) {
    if (!indices_validos(g, u, v) || u == v || incremento <= 0) {
        return 0;
    }

    size_t uv = (size_t)u * g->n + v;
    size_t vu = (size_t)v * g->n + u;
    int peso = g->pesos[uv];

    if (peso > INT_MAX - incremento || (peso == 0 && g->m == LONG_MAX)) {
        return 0;
    }

    g->pesos[uv] = peso + incremento;
    g->pesos[vu] = peso + incremento;

    if (peso == 0) {
        g->m++;
    }

    return 1;
}

int grafo_ponderado_peso(const GrafoPonderado *g, int u, int v) {
    if (!indices_validos(g, u, v)) {
        return -1;
    }

    return g->pesos[(size_t)u * g->n + v];
}

int grafo_ponderado_num_vertices(const GrafoPonderado *g) {
    return g == NULL ? 0 : g->n;
}

long grafo_ponderado_num_arestas(const GrafoPonderado *g) {
    return g == NULL ? 0 : g->m;
}

long grafo_ponderado_memoria_bytes(const GrafoPonderado *g) {
    if (g == NULL) {
        return 0;
    }

    return (long)(sizeof(GrafoPonderado) + (size_t)g->n * g->n * sizeof(int));
}
