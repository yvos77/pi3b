#include <assert.h>
#include <stdio.h>
#include "leitura.h"
#include "projecao.h"

static void verificar_estrutura(const GrafoPonderado *g) {
    assert(g != NULL);
    int n = grafo_ponderado_num_vertices(g);
    long arestas = 0;

    for (int u = 0; u < n; u++) {
        assert(grafo_ponderado_peso(g, u, u) == 0);

        for (int v = u + 1; v < n; v++) {
            int peso = grafo_ponderado_peso(g, u, v);
            assert(peso >= 0);
            assert(peso == grafo_ponderado_peso(g, v, u));
            if (peso > 0) {
                arestas++;
            }
        }
    }

    assert(grafo_ponderado_num_arestas(g) == arestas);
}

static void testar_exemplo(int tipo, int repetir_compras) {
    Grafo *g = grafo_criar(tipo, 3, 4);
    assert(g != NULL);

    /* Produtos locais P0, P1, P2, P3 ocupam os indices originais 3, 4, 5, 6. */
    grafo_add_aresta(g, 0, 3);
    grafo_add_aresta(g, 0, 4);
    grafo_add_aresta(g, 0, 5);
    grafo_add_aresta(g, 1, 3);
    grafo_add_aresta(g, 1, 4);
    grafo_add_aresta(g, 2, 4);
    grafo_add_aresta(g, 2, 6);

    if (repetir_compras) {
        /* Na lista, o grau ultrapassa n; cada usuario ainda conta uma so vez. */
        for (int i = 0; i < 10; i++) {
            grafo_add_aresta(g, 0, 3);
            grafo_add_aresta(g, 1, 4);
        }
    }

    const Grafo antes = *g;
    int adjacencia_antes[7][7];
    int graus_antes[7];

    for (int u = 0; u < 7; u++) {
        g->rotulo[u] = u % 3;
        graus_antes[u] = grafo_grau(g, u);
        for (int v = 0; v < 7; v++) {
            adjacencia_antes[u][v] = grafo_tem_aresta(g, u, v);
        }
    }

    GrafoPonderado *projecao = projetar_produtos(g);
    assert(projecao != NULL);
    assert(grafo_ponderado_num_vertices(projecao) == 4);
    assert(grafo_ponderado_num_arestas(projecao) == 4);

    const int esperado[4][4] = {
        {0, 2, 1, 0},
        {2, 0, 1, 1},
        {1, 1, 0, 0},
        {0, 1, 0, 0}
    };

    for (int u = 0; u < 4; u++) {
        for (int v = 0; v < 4; v++) {
            assert(grafo_ponderado_peso(projecao, u, v) == esperado[u][v]);
        }
    }

    /* Metadados, indices, adjacencias, graus e rotulos originais preservados. */
    assert(g->tipo == antes.tipo && g->n == antes.n && g->m == antes.m);
    assert(g->n_usuarios == antes.n_usuarios && g->n_produtos == antes.n_produtos);
    assert(g->lista == antes.lista && g->matriz == antes.matriz);
    assert(g->rotulo == antes.rotulo);

    for (int u = 0; u < 7; u++) {
        assert(g->rotulo[u] == u % 3);
        assert(grafo_grau(g, u) == graus_antes[u]);
        for (int v = 0; v < 7; v++) {
            assert(grafo_tem_aresta(g, u, v) == adjacencia_antes[u][v]);
        }
    }

    grafo_ponderado_liberar(projecao);
    grafo_liberar(g);
}

static void testar_sem_pares(int tipo) {
    const int tamanhos[][2] = {{2, 3}, {0, 4}, {3, 0}, {1, 1}};

    for (size_t i = 0; i < sizeof(tamanhos) / sizeof(tamanhos[0]); i++) {
        int usuarios = tamanhos[i][0];
        int produtos = tamanhos[i][1];
        Grafo *g = grafo_criar(tipo, usuarios, produtos);
        assert(g != NULL);

        GrafoPonderado *projecao = projetar_produtos(g);
        assert(projecao != NULL);
        assert(grafo_ponderado_num_vertices(projecao) == produtos);
        assert(grafo_ponderado_num_arestas(projecao) == 0);
        verificar_estrutura(projecao);
        grafo_ponderado_liberar(projecao);

        if (usuarios > 0 && produtos > 0) {
            /* Uma unica compra distinta por usuario nao cria pares. */
            for (int u = 0; u < usuarios; u++) {
                grafo_add_aresta(g, u, usuarios);
                grafo_add_aresta(g, u, usuarios);
            }

            projecao = projetar_produtos(g);
            assert(projecao != NULL);
            assert(grafo_ponderado_num_vertices(projecao) == produtos);
            assert(grafo_ponderado_num_arestas(projecao) == 0);
            verificar_estrutura(projecao);
            grafo_ponderado_liberar(projecao);
        }

        grafo_liberar(g);
    }

    Grafo vazio = {0};
    vazio.tipo = tipo;
    GrafoPonderado *projecao = projetar_produtos(&vazio);
    assert(projecao != NULL);
    assert(grafo_ponderado_num_vertices(projecao) == 0);
    assert(grafo_ponderado_num_arestas(projecao) == 0);
    grafo_ponderado_liberar(projecao);
}

static void testar_entrada_invalida(void) {
    assert(projetar_produtos(NULL) == NULL);

    Grafo invalido = {0};
    invalido.tipo = -1;
    assert(projetar_produtos(&invalido) == NULL);

    invalido.tipo = LISTA;
    invalido.n = 1;
    invalido.n_usuarios = 1;
    invalido.n_produtos = 1;
    assert(projetar_produtos(&invalido) == NULL);

    invalido.n = 2;
    assert(projetar_produtos(&invalido) == NULL);
    invalido.tipo = MATRIZ;
    assert(projetar_produtos(&invalido) == NULL);
    invalido.n_produtos = -1;
    assert(projetar_produtos(&invalido) == NULL);
}

static void validar_dataset_real(void) {
    Grafo *g = ler_dataset("dados", LISTA);
    assert(g != NULL);
    assert(g->n_produtos == 600);

    GrafoPonderado *projecao = projetar_produtos(g);
    assert(projecao != NULL);
    assert(grafo_ponderado_num_vertices(projecao) == 600);
    assert(grafo_ponderado_num_arestas(projecao) > 0);
    verificar_estrutura(projecao);

    printf("Dataset real: vertices=%d arestas=%ld memoria=%ld bytes\n",
           grafo_ponderado_num_vertices(projecao),
           grafo_ponderado_num_arestas(projecao),
           grafo_ponderado_memoria_bytes(projecao));

    grafo_ponderado_liberar(projecao);
    grafo_liberar(g);
}

int main(void) {
    testar_exemplo(LISTA, 0);
    testar_exemplo(MATRIZ, 0);
    testar_exemplo(LISTA, 1);
    testar_exemplo(MATRIZ, 1);
    testar_sem_pares(LISTA);
    testar_sem_pares(MATRIZ);
    testar_entrada_invalida();
    printf("Testes pequenos: passaram (lista, matriz, compras repetidas e casos vazios).\n");
    validar_dataset_real();
    return 0;
}
