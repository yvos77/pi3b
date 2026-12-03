#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "grafo_ponderado.h"

static void testar_criacao_sem_arestas(void) {
    GrafoPonderado *g = grafo_ponderado_criar(4);
    assert(g != NULL);
    assert(g->pesos != NULL);
    assert(grafo_ponderado_num_vertices(g) == 4);
    assert(grafo_ponderado_num_arestas(g) == 0);

    for (int u = 0; u < 4; u++) {
        for (int v = 0; v < 4; v++) {
            assert(grafo_ponderado_peso(g, u, v) == 0);
        }
    }

    grafo_ponderado_liberar(g);
}

static void testar_n_zero(void) {
    GrafoPonderado *g = grafo_ponderado_criar(0);
    assert(g != NULL);
    assert(g->pesos == NULL);
    assert(grafo_ponderado_num_vertices(g) == 0);
    assert(grafo_ponderado_num_arestas(g) == 0);
    assert(grafo_ponderado_peso(g, 0, 0) == -1);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 1) == 0);
    assert(grafo_ponderado_memoria_bytes(g) == (long)sizeof(GrafoPonderado));
    grafo_ponderado_liberar(g);
}

static void testar_incremento_e_simetria(void) {
    GrafoPonderado *g = grafo_ponderado_criar(3);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 2, 5) == 1);
    assert(grafo_ponderado_peso(g, 0, 2) == 5);
    assert(grafo_ponderado_peso(g, 2, 0) == 5);
    assert(grafo_ponderado_peso(g, 0, 1) == 0);
    assert(grafo_ponderado_peso(g, 2, 2) == 0);
    assert(grafo_ponderado_num_vertices(g) == 3);
    assert(grafo_ponderado_num_arestas(g) == 1);
    grafo_ponderado_liberar(g);
}

static void testar_incremento_repetido(void) {
    GrafoPonderado *g = grafo_ponderado_criar(2);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 2) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 3) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 1, 0, 4) == 1);
    assert(grafo_ponderado_peso(g, 0, 1) == 9);
    assert(grafo_ponderado_peso(g, 1, 0) == 9);
    assert(grafo_ponderado_num_arestas(g) == 1);
    grafo_ponderado_liberar(g);
}

static void testar_multiplas_arestas(void) {
    GrafoPonderado *g = grafo_ponderado_criar(4);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 1) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 1, 2, 2) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 0, 3, 3) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 2, 3, 4) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 3, 0, 2) == 1);
    assert(grafo_ponderado_num_arestas(g) == 4);
    assert(grafo_ponderado_peso(g, 0, 1) == 1);
    assert(grafo_ponderado_peso(g, 1, 2) == 2);
    assert(grafo_ponderado_peso(g, 0, 3) == 5);
    assert(grafo_ponderado_peso(g, 2, 3) == 4);
    assert(grafo_ponderado_peso(g, 0, 2) == 0);
    grafo_ponderado_liberar(g);
}

static void testar_lacos(void) {
    GrafoPonderado *g = grafo_ponderado_criar(3);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 5) == 1);

    for (int u = 0; u < 3; u++) {
        assert(grafo_ponderado_incrementar_peso(g, u, u, 1) == 0);
        assert(grafo_ponderado_peso(g, u, u) == 0);
    }

    assert(grafo_ponderado_peso(g, 0, 1) == 5);
    assert(grafo_ponderado_num_arestas(g) == 1);
    grafo_ponderado_liberar(g);
}

static void testar_indices_invalidos(void) {
    GrafoPonderado *g = grafo_ponderado_criar(3);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 2) == 1);

    int antes[9];
    memcpy(antes, g->pesos, sizeof(antes));
    const int indices[] = {-1, 3, INT_MIN, INT_MAX};

    for (size_t i = 0; i < sizeof(indices) / sizeof(indices[0]); i++) {
        assert(grafo_ponderado_incrementar_peso(g, indices[i], 1, 1) == 0);
        assert(grafo_ponderado_incrementar_peso(g, 1, indices[i], 1) == 0);
        assert(grafo_ponderado_peso(g, indices[i], 1) == -1);
        assert(grafo_ponderado_peso(g, 1, indices[i]) == -1);
    }

    assert(memcmp(antes, g->pesos, sizeof(antes)) == 0);
    assert(grafo_ponderado_num_arestas(g) == 1);
    grafo_ponderado_liberar(g);
}

static void testar_incrementos_invalidos(void) {
    GrafoPonderado *g = grafo_ponderado_criar(3);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 2) == 1);
    const int incrementos[] = {0, -1, INT_MIN};

    for (size_t i = 0; i < sizeof(incrementos) / sizeof(incrementos[0]); i++) {
        assert(grafo_ponderado_incrementar_peso(g, 0, 1, incrementos[i]) == 0);
        assert(grafo_ponderado_incrementar_peso(g, 1, 2, incrementos[i]) == 0);
    }

    assert(grafo_ponderado_peso(g, 0, 1) == 2);
    assert(grafo_ponderado_peso(g, 1, 0) == 2);
    assert(grafo_ponderado_peso(g, 1, 2) == 0);
    assert(grafo_ponderado_peso(g, 2, 1) == 0);
    assert(grafo_ponderado_num_arestas(g) == 1);
    grafo_ponderado_liberar(g);
}

static void testar_overflow_do_peso(void) {
    GrafoPonderado *g = grafo_ponderado_criar(3);
    assert(g != NULL);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, INT_MAX - 2) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 1, 0, 2) == 1);
    assert(grafo_ponderado_incrementar_peso(g, 1, 2, INT_MAX) == 1);

    int antes[9];
    memcpy(antes, g->pesos, sizeof(antes));
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 1) == 0);
    assert(grafo_ponderado_incrementar_peso(g, 1, 0, INT_MAX) == 0);
    assert(grafo_ponderado_peso(g, 0, 1) == INT_MAX);
    assert(grafo_ponderado_peso(g, 1, 0) == INT_MAX);
    assert(memcmp(antes, g->pesos, sizeof(antes)) == 0);
    assert(grafo_ponderado_num_arestas(g) == 2);
    grafo_ponderado_liberar(g);
}

static void testar_memoria(void) {
    GrafoPonderado *g = grafo_ponderado_criar(4);
    assert(g != NULL);
    long esperado = (long)(sizeof(GrafoPonderado) + 16 * sizeof(int));
    assert(grafo_ponderado_memoria_bytes(g) == esperado);
    assert(grafo_ponderado_incrementar_peso(g, 0, 1, 1) == 1);
    assert(grafo_ponderado_memoria_bytes(g) == esperado);
    grafo_ponderado_liberar(g);
}

static void testar_argumentos_nulos(void) {
    assert(grafo_ponderado_incrementar_peso(NULL, 0, 1, 1) == 0);
    assert(grafo_ponderado_peso(NULL, 0, 1) == -1);
    assert(grafo_ponderado_num_vertices(NULL) == 0);
    assert(grafo_ponderado_num_arestas(NULL) == 0);
    assert(grafo_ponderado_memoria_bytes(NULL) == 0);
    grafo_ponderado_liberar(NULL);
}

static void testar_criacao_invalida(void) {
    assert(grafo_ponderado_criar(-1) == NULL);
    assert(grafo_ponderado_criar(INT_MIN) == NULL);
    /* O tamanho nao cabe na estimativa long; rejeita antes de alocar. */
    assert(grafo_ponderado_criar(INT_MAX) == NULL);
}

int main(void) {
    testar_criacao_sem_arestas();
    testar_n_zero();
    testar_incremento_e_simetria();
    testar_incremento_repetido();
    testar_multiplas_arestas();
    testar_lacos();
    testar_indices_invalidos();
    testar_incrementos_invalidos();
    testar_overflow_do_peso();
    testar_memoria();
    testar_argumentos_nulos();
    testar_criacao_invalida();
    printf("Grafo ponderado: 12 testes passaram.\n");
    return 0;
}
