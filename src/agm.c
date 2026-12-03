#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include "agm.h"

ResultadoAGM *agm_maxima(const GrafoPonderado *g) {
    if (g == NULL || g->n < 0 || (g->n > 0 && g->pesos == NULL)) {
        return NULL;
    }

    size_t n = (size_t)g->n;

    if (n > SIZE_MAX / sizeof(int) ||
        (n > 1 && n - 1 > SIZE_MAX / sizeof(ArestaAGM))) {
        return NULL;
    }

    ResultadoAGM *resultado = calloc(1, sizeof(ResultadoAGM));

    if (resultado == NULL) {
        return NULL;
    }

    resultado->n_vertices = g->n;

    if (n == 0) {
        return resultado;
    }

    unsigned char *visitado = calloc(n, sizeof(unsigned char));
    int *melhor_peso = calloc(n, sizeof(int));
    int *pai = malloc(n * sizeof(int));

    if (n > 1) {
        resultado->arestas = malloc((n - 1) * sizeof(ArestaAGM));
    }

    if (visitado == NULL || melhor_peso == NULL || pai == NULL ||
        (n > 1 && resultado->arestas == NULL)) {
        goto erro;
    }

    for (int v = 0; v < g->n; v++) {
        pai[v] = -1;
    }

    for (int passo = 0; passo < g->n; passo++) {
        int u = -1;

        /* Maior aresta candidata; empates na selecao mantem o menor indice. */
        for (int v = 0; v < g->n; v++) {
            if (!visitado[v] && (u == -1 || melhor_peso[v] > melhor_peso[u])) {
                u = v;
            }
        }

        if (u == -1) {
            goto erro;
        }

        if (pai[u] == -1) {
            /* Sem candidato positivo: inicia Prim na proxima componente. */
            resultado->n_componentes++;
        } else {
            if (resultado->arestas == NULL ||
                resultado->peso_total > LLONG_MAX - melhor_peso[u]) {
                goto erro;
            }

            ArestaAGM *aresta = &resultado->arestas[resultado->n_arestas];
            aresta->u = pai[u];
            aresta->v = u;
            aresta->peso = melhor_peso[u];
            resultado->n_arestas++;
            resultado->peso_total += melhor_peso[u];
        }

        visitado[u] = 1;

        for (int v = 0; v < g->n; v++) {
            if (!visitado[v]) {
                int peso = grafo_ponderado_peso(g, u, v);

                /* Peso zero significa ausencia de aresta. */
                if (peso > melhor_peso[v]) {
                    melhor_peso[v] = peso;
                    pai[v] = u;
                }
            }
        }
    }

    free(pai);
    free(melhor_peso);
    free(visitado);
    return resultado;

erro:
    free(pai);
    free(melhor_peso);
    free(visitado);
    agm_liberar(resultado);
    return NULL;
}

void agm_liberar(ResultadoAGM *resultado) {
    if (resultado == NULL) {
        return;
    }

    free(resultado->arestas);
    free(resultado);
}
