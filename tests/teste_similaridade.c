#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "leitura.h"
#include "similaridade.h"

static void verificar_estrutura(const GrafoSimilaridade *g) {
    assert(g != NULL && g->n >= 0 && g->m >= 0 && g->k > 0);
    assert(g->criterio == SIMILARIDADE_LIMIAR ||
           g->criterio == SIMILARIDADE_EXATA_10);
    if (g->criterio == SIMILARIDADE_EXATA_10) {
        assert(g->k == 10);
        assert(g->n == 0 || g->usuarios_originais != NULL);
    } else {
        assert(g->usuarios_originais == NULL);
    }
    long arestas = 0;
    for (int u = 0; u < g->n; u++) {
        assert(similaridade_usuario_original(g, u) >= 0);
        if (g->criterio == SIMILARIDADE_LIMIAR) {
            assert(similaridade_usuario_original(g, u) == u);
        } else if (u > 0) {
            assert(similaridade_usuario_original(g, u - 1) <
                   similaridade_usuario_original(g, u));
        }
        int grau = 0;
        assert(similaridade_tem_aresta(g, u, u) == 0);
        for (int v = 0; v < g->n; v++) {
            int adjacente = similaridade_tem_aresta(g, u, v);
            assert(adjacente == 0 || adjacente == 1);
            assert(adjacente == similaridade_tem_aresta(g, v, u));
            grau += adjacente;
            if (u < v) {
                arestas += adjacente;
            }
        }
        assert(similaridade_grau(g, u) == grau);
    }
    assert(g->m == arestas);
    assert(similaridade_densidade(g) >= 0.0);
    assert(similaridade_densidade(g) <= 1.0);
}

static void testar_exemplo(int tipo, int repetir_compras) {
    Grafo *g = grafo_criar(tipo, 4, 4);
    assert(g != NULL);
    /* U0 e U1: P0,P1,P2; U2: P1,P2; U3: P3. Produtos originais: 4..7. */
    grafo_add_aresta(g, 0, 4);
    grafo_add_aresta(g, 0, 5);
    grafo_add_aresta(g, 0, 6);
    grafo_add_aresta(g, 1, 4);
    grafo_add_aresta(g, 1, 5);
    grafo_add_aresta(g, 1, 6);
    grafo_add_aresta(g, 2, 5);
    grafo_add_aresta(g, 2, 6);
    grafo_add_aresta(g, 3, 7);

    if (repetir_compras) {
        for (int i = 0; i < 10; i++) {
            grafo_add_aresta(g, 0, 4);
            grafo_add_aresta(g, 1, 4);
        }
    }

    const Grafo antes = *g;
    int graus_antes[8];
    int adjacencia_antes[8][8];
    for (int u = 0; u < 8; u++) {
        g->rotulo[u] = u % 3;
        graus_antes[u] = grafo_grau(g, u);
        for (int v = 0; v < 8; v++) {
            adjacencia_antes[u][v] = grafo_tem_aresta(g, u, v);
        }
    }

    const char esperado_k3[4][4] = {
        {0, 1, 0, 0}, {1, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}
    };
    const char esperado_k2[4][4] = {
        {0, 1, 1, 0}, {1, 0, 1, 0}, {1, 1, 0, 0}, {0, 0, 0, 0}
    };
    const int limiares[] = {3, 2, 4, 10};

    for (size_t i = 0; i < sizeof(limiares) / sizeof(limiares[0]); i++) {
        int k = limiares[i];
        GrafoSimilaridade *s = construir_similaridade(g, k);
        verificar_estrutura(s);
        assert(s->n == 4 && s->k == k);
        assert(s->m == (k == 3 ? 1 : k == 2 ? 3 : 0));
        double esperado = k == 3 ? 1.0 / 6.0 : k == 2 ? 0.5 : 0.0;
        assert(similaridade_densidade(s) == esperado);

        for (int u = 0; u < 4; u++) {
            for (int v = 0; v < 4; v++) {
                int adjacente = k == 3 ? esperado_k3[u][v] :
                                k == 2 ? esperado_k2[u][v] : 0;
                assert(similaridade_tem_aresta(s, u, v) == adjacente);
            }
        }

        const int invalidos[] = {-1, 4, INT_MIN, INT_MAX};
        for (size_t j = 0; j < sizeof(invalidos) / sizeof(invalidos[0]); j++) {
            assert(similaridade_tem_aresta(s, invalidos[j], 0) == -1);
            assert(similaridade_tem_aresta(s, 0, invalidos[j]) == -1);
            assert(similaridade_grau(s, invalidos[j]) == -1);
            assert(similaridade_usuario_original(s, invalidos[j]) == -1);
        }
        similaridade_liberar(s);
    }

    assert(g->n == antes.n && g->m == antes.m && g->tipo == antes.tipo);
    assert(g->n_usuarios == antes.n_usuarios && g->n_produtos == antes.n_produtos);
    assert(g->lista == antes.lista && g->matriz == antes.matriz);
    assert(g->rotulo == antes.rotulo);
    for (int u = 0; u < 8; u++) {
        assert(g->rotulo[u] == u % 3);
        assert(grafo_grau(g, u) == graus_antes[u]);
        for (int v = 0; v < 8; v++) {
            assert(grafo_tem_aresta(g, u, v) == adjacencia_antes[u][v]);
        }
    }
    grafo_liberar(g);
}

static void testar_casos_vazios(int tipo) {
    const int tamanhos[][2] = {{0, 4}, {3, 0}, {1, 2}, {3, 2}};
    for (size_t i = 0; i < sizeof(tamanhos) / sizeof(tamanhos[0]); i++) {
        int usuarios = tamanhos[i][0];
        int produtos = tamanhos[i][1];
        Grafo *g = grafo_criar(tipo, usuarios, produtos);
        assert(g != NULL);
        GrafoSimilaridade *s = construir_similaridade(g, 1);
        verificar_estrutura(s);
        assert(s->n == usuarios && s->m == 0);
        assert(similaridade_densidade(s) == 0.0);
        similaridade_liberar(s);

        s = construir_similaridade_exata_10(g);
        verificar_estrutura(s);
        assert(s->criterio == SIMILARIDADE_EXATA_10 && s->n == 0 && s->m == 0);
        similaridade_liberar(s);

        if (usuarios > 0 && produtos > 0) {
            for (int u = 0; u < usuarios; u++) {
                grafo_add_aresta(g, u, usuarios);
                grafo_add_aresta(g, u, usuarios);
            }
            s = construir_similaridade(g, 1);
            verificar_estrutura(s);
            assert(s->n == usuarios && s->m == usuarios * (usuarios - 1) / 2);
            similaridade_liberar(s);

            /* Repetir uma compra nao faz dois produtos serem compartilhados. */
            s = construir_similaridade(g, 2);
            verificar_estrutura(s);
            assert(s->m == 0);
            similaridade_liberar(s);
        }
        grafo_liberar(g);
    }

    Grafo vazio = {0};
    vazio.tipo = tipo;
    GrafoSimilaridade *s = construir_similaridade(&vazio, 10);
    verificar_estrutura(s);
    assert(s->n == 0 && s->m == 0 && s->matriz == NULL && s->k == 10);
    similaridade_liberar(s);
}

static void testar_entrada_invalida(void) {
    assert(construir_similaridade(NULL, 10) == NULL);
    assert(construir_similaridade_limiar(NULL, 10) == NULL);
    assert(construir_similaridade_exata_10(NULL) == NULL);
    Grafo vazio = {0};
    assert(construir_similaridade(&vazio, 0) == NULL);
    assert(construir_similaridade(&vazio, -1) == NULL);
    assert(construir_similaridade(&vazio, INT_MIN) == NULL);

    Grafo invalido = {0};
    invalido.tipo = -1;
    assert(construir_similaridade(&invalido, 10) == NULL);
    assert(construir_similaridade_exata_10(&invalido) == NULL);
    invalido.tipo = LISTA;
    invalido.n = 1;
    invalido.n_usuarios = 1;
    invalido.n_produtos = 1;
    assert(construir_similaridade(&invalido, 10) == NULL);
    assert(construir_similaridade_exata_10(&invalido) == NULL);
    invalido.n = 2;
    assert(construir_similaridade(&invalido, 10) == NULL);
    assert(construir_similaridade_exata_10(&invalido) == NULL);
    invalido.tipo = MATRIZ;
    assert(construir_similaridade(&invalido, 10) == NULL);
    assert(construir_similaridade_exata_10(&invalido) == NULL);

    assert(similaridade_tem_aresta(NULL, 0, 1) == -1);
    assert(similaridade_grau(NULL, 0) == -1);
    assert(similaridade_usuario_original(NULL, 0) == -1);
    assert(similaridade_densidade(NULL) == 0.0);
    similaridade_liberar(NULL);
}

static void testar_exato_10(int tipo, int repetir_compras) {
    Grafo *g = grafo_criar(tipo, 8, 11);
    assert(g != NULL);
    for (int p = 0; p < 10; p++) {
        grafo_add_aresta(g, 0, 8 + p);
        grafo_add_aresta(g, 1, 8 + 9 - p); /* Mesma cesta em ordem inversa. */
        grafo_add_aresta(g, 3, 8 + p);
        grafo_add_aresta(g, 4, 8 + (p + 3) % 10); /* Terceiro membro do grupo. */
    }
    grafo_add_aresta(g, 3, 8 + 10); /* U3 tem 11 produtos distintos. */
    for (int p = 0; p < 9; p++) {
        grafo_add_aresta(g, 2, 8 + p);
        grafo_add_aresta(g, 5, 8 + p);
        grafo_add_aresta(g, 6, 8 + p); /* U2 e U6 tem a mesma cesta de 9. */
    }
    grafo_add_aresta(g, 5, 8 + 10); /* U5 tem 10, mas so 9 iguais aos de U0. */

    if (repetir_compras) {
        for (int u = 0; u < 7; u++) {
            for (int i = 0; i < 25; i++) {
                grafo_add_aresta(g, u, 8);
            }
        }
    }

    const Grafo antes = *g;
    int graus_antes[19];
    int adjacencia_antes[19][19];
    for (int u = 0; u < 19; u++) {
        g->rotulo[u] = u % 3;
        graus_antes[u] = grafo_grau(g, u);
        for (int v = 0; v < 19; v++) {
            adjacencia_antes[u][v] = grafo_tem_aresta(g, u, v);
        }
    }

    GrafoSimilaridade *s = construir_similaridade_exata_10(g);
    verificar_estrutura(s);
    assert(s->criterio == SIMILARIDADE_EXATA_10 && s->n == 4 && s->m == 3);
    const int originais[] = {0, 1, 4, 5};
    for (int u = 0; u < 4; u++) {
        assert(similaridade_usuario_original(s, u) == originais[u]);
        for (int v = 0; v < 4; v++) {
            /* U0, U1 e U4 formam o triangulo; U5 e elegivel, mas isolado. */
            assert(similaridade_tem_aresta(s, u, v) == (u != v && u < 3 && v < 3));
        }
    }
    assert(similaridade_usuario_original(s, -1) == -1);
    assert(similaridade_usuario_original(s, 4) == -1);
    similaridade_liberar(s);

    s = construir_similaridade_limiar(g, 10);
    verificar_estrutura(s);
    assert(s->criterio == SIMILARIDADE_LIMIAR && s->n == 8 && s->m == 7);
    assert(similaridade_tem_aresta(s, 0, 3) == 1); /* O auxiliar aceita a cesta maior. */
    assert(similaridade_tem_aresta(s, 3, 5) == 1);
    assert(similaridade_tem_aresta(s, 0, 5) == 0);
    similaridade_liberar(s);

    assert(g->n == antes.n && g->m == antes.m && g->tipo == antes.tipo);
    assert(g->n_usuarios == antes.n_usuarios && g->n_produtos == antes.n_produtos);
    assert(g->lista == antes.lista && g->matriz == antes.matriz);
    assert(g->rotulo == antes.rotulo);
    for (int u = 0; u < 19; u++) {
        assert(g->rotulo[u] == u % 3);
        assert(grafo_grau(g, u) == graus_antes[u]);
        for (int v = 0; v < 19; v++) {
            assert(grafo_tem_aresta(g, u, v) == adjacencia_antes[u][v]);
        }
    }
    grafo_liberar(g);
}

static void testar_exato_unitario_e_vazio(int tipo) {
    Grafo *g = grafo_criar(tipo, 3, 11);
    assert(g != NULL);
    for (int p = 0; p < 11; p++) {
        grafo_add_aresta(g, 1, 3 + p);
        if (p < 9) {
            grafo_add_aresta(g, 0, 3 + p);
        }
        if (p < 10) {
            grafo_add_aresta(g, 2, 3 + p);
        }
    }
    GrafoSimilaridade *s = construir_similaridade_exata_10(g);
    verificar_estrutura(s);
    assert(s->n == 1 && s->m == 0);
    assert(similaridade_usuario_original(s, 0) == 2);
    assert(similaridade_grau(s, 0) == 0 && similaridade_densidade(s) == 0.0);
    similaridade_liberar(s);

    grafo_add_aresta(g, 2, 3 + 10);
    s = construir_similaridade_exata_10(g);
    verificar_estrutura(s);
    assert(s->n == 0 && s->m == 0 && s->usuarios_originais == NULL);
    assert(similaridade_usuario_original(s, 0) == -1);
    similaridade_liberar(s);
    grafo_liberar(g);
}

static void imprimir_resumo_similaridade(const char *nome, const GrafoSimilaridade *s) {
    int maior_grau = 0;
    int isolados = 0;
    for (int u = 0; u < s->n; u++) {
        int grau = similaridade_grau(s, u);
        if (grau > maior_grau) {
            maior_grau = grau;
        }
        if (grau == 0) {
            isolados++;
        }
    }

    printf("Dataset %s: %s=%d arestas=%ld densidade=%.9f "
           "maior_grau=%d isolados=%d\n",
           nome, s->criterio == SIMILARIDADE_EXATA_10 ? "elegiveis" : "usuarios",
           s->n, s->m, similaridade_densidade(s), maior_grau, isolados);
}

static void imprimir_componentes_nao_triviais(const GrafoSimilaridade *s) {
    unsigned char *visitado = s->n > 0 ? calloc((size_t)s->n, 1) : NULL;
    int *fila = s->n > 0 ? malloc((size_t)s->n * sizeof(int)) : NULL;
    assert(s->n == 0 || (visitado != NULL && fila != NULL));
    int primeira = 1;
    printf("Componentes nao triviais (exato 10): [");
    for (int inicio = 0; inicio < s->n; inicio++) {
        if (visitado[inicio]) {
            continue;
        }
        int frente = 0, fim = 0;
        fila[fim++] = inicio;
        visitado[inicio] = 1;
        while (frente < fim) {
            int u = fila[frente++];
            for (int v = 0; v < s->n; v++) {
                if (!visitado[v] && similaridade_tem_aresta(s, u, v) == 1) {
                    visitado[v] = 1;
                    fila[fim++] = v;
                }
            }
        }
        if (fim > 1) {
            printf("%s%d", primeira ? "" : ", ", fim);
            primeira = 0;
        }
    }
    printf("]\n");
    free(fila);
    free(visitado);
}

static void validar_dataset_real(void) {
    Grafo *g = ler_dataset("dados", LISTA);
    assert(g != NULL && g->n_usuarios == 1500);
    GrafoSimilaridade *exato = construir_similaridade_exata_10(g);
    verificar_estrutura(exato);
    assert(exato->criterio == SIMILARIDADE_EXATA_10);

    /* Confere elegibilidade por consultas distintas na API do grafo original. */
    int elegiveis = 0;
    for (int u = 0; u < g->n_usuarios; u++) {
        int distintos = 0;
        for (int p = g->n_usuarios; p < g->n; p++) {
            distintos += grafo_tem_aresta(g, u, p) != 0;
        }
        if (distintos == 10) {
            assert(similaridade_usuario_original(exato, elegiveis) == u);
            elegiveis++;
        }
    }
    assert(exato->n == elegiveis);
    imprimir_resumo_similaridade("oficial (exato 10)", exato);
    imprimir_componentes_nao_triviais(exato);

    GrafoSimilaridade *limiar = construir_similaridade_limiar(g, 10);
    verificar_estrutura(limiar);
    assert(limiar->criterio == SIMILARIDADE_LIMIAR && limiar->n == 1500);
    imprimir_resumo_similaridade("auxiliar (limiar K=10)", limiar);
    similaridade_liberar(limiar);
    similaridade_liberar(exato);
    grafo_liberar(g);
}

int main(void) {
    testar_exemplo(LISTA, 0);
    testar_exemplo(MATRIZ, 0);
    testar_exemplo(LISTA, 1);
    testar_exemplo(MATRIZ, 1);
    testar_casos_vazios(LISTA);
    testar_casos_vazios(MATRIZ);
    testar_entrada_invalida();
    testar_exato_10(LISTA, 0);
    testar_exato_10(MATRIZ, 0);
    testar_exato_10(LISTA, 1);
    testar_exato_10(MATRIZ, 1);
    testar_exato_unitario_e_vazio(LISTA);
    testar_exato_unitario_e_vazio(MATRIZ);
    printf("Testes pequenos: passaram (exato 10 e limiar, lista, matriz e compras repetidas).\n");
    validar_dataset_real();
    return 0;
}
