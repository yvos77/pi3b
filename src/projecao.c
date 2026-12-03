#include <stdlib.h>
#include <string.h>
#include "projecao.h"

GrafoPonderado *projetar_produtos(const Grafo *g) {
    if (g == NULL || g->n < 0 || g->n_usuarios < 0 || g->n_produtos < 0 ||
        g->n_usuarios > g->n || g->n_produtos != g->n - g->n_usuarios ||
        (g->tipo != LISTA && g->tipo != MATRIZ)) {
        return NULL;
    }

    if (g->n > 0 && ((g->tipo == LISTA && g->lista == NULL) ||
                     (g->tipo == MATRIZ && g->matriz == NULL))) {
        return NULL;
    }

    GrafoPonderado *projecao = grafo_ponderado_criar(g->n_produtos);

    if (projecao == NULL) {
        return NULL;
    }

    if (g->n_produtos == 0 || g->n_usuarios == 0) {
        return projecao;
    }

    /* A criacao da matriz n_produtos x n_produtos ja validou este tamanho. */
    int *produtos = malloc((size_t)g->n_produtos * sizeof(int));
    unsigned char *comprados = calloc((size_t)g->n_produtos, sizeof(unsigned char));

    if (produtos == NULL || comprados == NULL) {
        goto erro;
    }

    for (int u = 0; u < g->n_usuarios; u++) {
        int quantidade = 0;
        memset(comprados, 0, (size_t)g->n_produtos * sizeof(unsigned char));

        if (g->tipo == LISTA) {
            /* Leitura direta preserva const e evita buffers limitados ao grau. */
            for (const No *atual = g->lista[u]; atual != NULL; atual = atual->prox) {
                if (atual->v < g->n_usuarios || atual->v >= g->n) {
                    goto erro;
                }

                int p = atual->v - g->n_usuarios;

                if (!comprados[p]) {
                    comprados[p] = 1;
                    produtos[quantidade++] = p;
                }
            }
        } else {
            /* Cada coluna de produto aparece uma unica vez na matriz. */
            for (int p = 0; p < g->n_produtos; p++) {
                int original = g->n_usuarios + p;

                if (g->matriz[(size_t)u * g->n + original]) {
                    produtos[quantidade++] = p;
                }
            }
        }

        /* Produtos unicos e i < j: sem lacos ou repeticao de pares por usuario. */
        for (int i = 0; i < quantidade; i++) {
            for (int j = i + 1; j < quantidade; j++) {
                if (!grafo_ponderado_incrementar_peso(projecao,
                                                     produtos[i], produtos[j], 1)) {
                    goto erro;
                }
            }
        }
    }

    free(comprados);
    free(produtos);
    return projecao;

erro:
    free(comprados);
    free(produtos);
    grafo_ponderado_liberar(projecao);
    return NULL;
}
