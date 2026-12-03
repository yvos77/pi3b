#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "agm.h"
#include "leitura.h"
#include "projecao.h"

/* Uniao de conjuntos usada apenas para verificar ciclos e cobertura no teste. */
static int raiz(int *pais, int v) {
    while (pais[v] != v) {
        pais[v] = pais[pais[v]];
        v = pais[v];
    }
    return v;
}

static void verificar_floresta(const GrafoPonderado *g, const ResultadoAGM *r) {
    assert(r != NULL);
    int n = grafo_ponderado_num_vertices(g);
    assert(r->n_vertices == n);
    assert(r->n_componentes >= 0 && r->n_componentes <= n);
    assert(r->n_arestas == n - r->n_componentes);

    int *pais = n > 0 ? malloc((size_t)n * sizeof(int)) : NULL;
    assert(n == 0 || pais != NULL);
    for (int v = 0; v < n; v++) {
        pais[v] = v;
    }

    long long soma = 0;
    for (int i = 0; i < r->n_arestas; i++) {
        const ArestaAGM *a = &r->arestas[i];
        assert(a->u >= 0 && a->u < n && a->v >= 0 && a->v < n);
        assert(a->u != a->v && a->peso > 0);
        assert(grafo_ponderado_peso(g, a->u, a->v) == a->peso);

        int origem = raiz(pais, a->u);
        int destino = raiz(pais, a->v);
        assert(origem != destino);
        pais[origem] = destino;
        soma += a->peso;
    }
    assert(soma == r->peso_total);

    int componentes = 0;
    for (int u = 0; u < n; u++) {
        if (raiz(pais, u) == u) {
            componentes++;
        }
        for (int v = u + 1; v < n; v++) {
            if (grafo_ponderado_peso(g, u, v) > 0) {
                /* Toda componente do original deve estar coberta pela floresta. */
                assert(raiz(pais, u) == raiz(pais, v));
            }
        }
    }
    assert(componentes == r->n_componentes);
    free(pais);
}

static int contem_aresta(const ResultadoAGM *r, int u, int v, int peso) {
    for (int i = 0; i < r->n_arestas; i++) {
        const ArestaAGM *a = &r->arestas[i];
        if (((a->u == u && a->v == v) || (a->u == v && a->v == u)) &&
            a->peso == peso) {
            return 1;
        }
    }
    return 0;
}

static void testar_exemplo(void) {
    GrafoPonderado *g = grafo_ponderado_criar(5);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 10));
    assert(grafo_ponderado_incrementar_peso(g, 0, 2, 5));
    assert(grafo_ponderado_incrementar_peso(g, 1, 2, 7));
    assert(grafo_ponderado_incrementar_peso(g, 1, 3, 8));
    assert(grafo_ponderado_incrementar_peso(g, 2, 3, 6));
    assert(grafo_ponderado_incrementar_peso(g, 2, 4, 4));
    assert(grafo_ponderado_incrementar_peso(g, 3, 4, 9));

    const GrafoPonderado antes = *g;
    int pesos_antes[25];
    memcpy(pesos_antes, g->pesos, sizeof(pesos_antes));

    ResultadoAGM *r = agm_maxima(g);
    verificar_floresta(g, r);
    assert(r->n_arestas == 4 && r->n_componentes == 1);
    /* Manualmente: 10 + 9 + 8 + 7 = 34. */
    assert(r->peso_total == 34);
    assert(contem_aresta(r, 0, 1, 10));
    assert(contem_aresta(r, 3, 4, 9));
    assert(contem_aresta(r, 1, 3, 8));
    assert(contem_aresta(r, 1, 2, 7));
    assert(g->n == antes.n && g->m == antes.m && g->pesos == antes.pesos);
    assert(memcmp(pesos_antes, g->pesos, sizeof(pesos_antes)) == 0);

    printf("Teste pequeno: passou; arestas=%d componentes=%d peso_total=%lld\n",
           r->n_arestas, r->n_componentes, r->peso_total);
    agm_liberar(r);
    grafo_ponderado_liberar(g);
}

static void testar_desconexo(void) {
    GrafoPonderado *g = grafo_ponderado_criar(7);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 3));
    assert(grafo_ponderado_incrementar_peso(g, 0, 2, 1));
    assert(grafo_ponderado_incrementar_peso(g, 1, 2, 5));
    assert(grafo_ponderado_incrementar_peso(g, 3, 4, 4));
    assert(grafo_ponderado_incrementar_peso(g, 3, 5, 9));
    assert(grafo_ponderado_incrementar_peso(g, 4, 5, 6));
    /* O vertice 6 permanece isolado e conta como a terceira componente. */

    ResultadoAGM *r = agm_maxima(g);
    verificar_floresta(g, r);
    assert(r->n_arestas == 4 && r->n_componentes == 3);
    assert(r->peso_total == 23);
    assert(contem_aresta(r, 0, 1, 3));
    assert(contem_aresta(r, 1, 2, 5));
    assert(contem_aresta(r, 3, 5, 9));
    assert(contem_aresta(r, 4, 5, 6));

    printf("Teste desconexo: passou; arestas=%d componentes=%d peso_total=%lld\n",
           r->n_arestas, r->n_componentes, r->peso_total);
    agm_liberar(r);
    grafo_ponderado_liberar(g);
}

static void testar_sem_arestas(void) {
    const int tamanhos[] = {0, 1, 4};
    for (size_t i = 0; i < sizeof(tamanhos) / sizeof(tamanhos[0]); i++) {
        GrafoPonderado *g = grafo_ponderado_criar(tamanhos[i]);
        assert(g != NULL);
        ResultadoAGM *r = agm_maxima(g);
        verificar_floresta(g, r);
        assert(r->n_componentes == tamanhos[i]);
        assert(r->n_arestas == 0 && r->peso_total == 0);
        agm_liberar(r);
        grafo_ponderado_liberar(g);
    }
}

static void testar_empates(void) {
    GrafoPonderado *g = grafo_ponderado_criar(3);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 5));
    assert(grafo_ponderado_incrementar_peso(g, 0, 2, 5));
    assert(grafo_ponderado_incrementar_peso(g, 1, 2, 5));
    ResultadoAGM *r = agm_maxima(g);
    verificar_floresta(g, r);
    assert(r->n_componentes == 1 && r->n_arestas == 2 && r->peso_total == 10);
    agm_liberar(r);
    grafo_ponderado_liberar(g);
}

static void testar_peso_total_longo(void) {
    GrafoPonderado *g = grafo_ponderado_criar(3);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, INT_MAX));
    assert(grafo_ponderado_incrementar_peso(g, 1, 2, INT_MAX));
    assert(grafo_ponderado_incrementar_peso(g, 0, 2, 1));
    ResultadoAGM *r = agm_maxima(g);
    verificar_floresta(g, r);
    assert(r->peso_total == 2LL * INT_MAX);
    agm_liberar(r);
    grafo_ponderado_liberar(g);
}

static void testar_entrada_invalida(void) {
    assert(agm_maxima(NULL) == NULL);
    GrafoPonderado invalido = {0};
    invalido.n = -1;
    assert(agm_maxima(&invalido) == NULL);
    invalido.n = 1;
    assert(agm_maxima(&invalido) == NULL);
    agm_liberar(NULL);
}

static void validar_dataset_real(void) {
    Grafo *original = ler_dataset("dados", LISTA);
    assert(original != NULL);
    GrafoPonderado *projecao = projetar_produtos(original);
    assert(projecao != NULL);
    assert(grafo_ponderado_num_vertices(projecao) == 600);

    ResultadoAGM *r = agm_maxima(projecao);
    verificar_floresta(projecao, r);

    printf("Dataset real: vertices=%d arestas_grafo=%ld componentes=%d "
           "arestas_floresta=%d peso_total=%lld\n",
           r->n_vertices, grafo_ponderado_num_arestas(projecao),
           r->n_componentes, r->n_arestas, r->peso_total);

    agm_liberar(r);
    grafo_ponderado_liberar(projecao);
    grafo_liberar(original);
}

int main(void) {
    testar_exemplo();
    testar_desconexo();
    testar_sem_arestas();
    testar_empates();
    testar_peso_total_longo();
    testar_entrada_invalida();
    validar_dataset_real();
    return 0;
}
