#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "similaridade.h"

static int preencher_compras(const Grafo *g, char *compras, int *quantidades) {
    for (int u = 0; u < g->n_usuarios; u++) {
        char *linha = compras + (size_t)u * g->n_produtos;

        if (g->tipo == LISTA) {
            for (const No *atual = g->lista[u]; atual != NULL; atual = atual->prox) {
                if (atual->v < g->n_usuarios || atual->v >= g->n) {
                    return 0;
                }

                int p = atual->v - g->n_usuarios;
                if (!linha[p]) {
                    linha[p] = 1;
                    quantidades[u]++;
                }
            }
        } else {
            for (int p = 0; p < g->n_produtos; p++) {
                int original = g->n_usuarios + p;
                if (g->matriz[(size_t)u * g->n + original]) {
                    linha[p] = 1;
                    quantidades[u]++;
                }
            }
        }
    }
    return 1;
}

static int entrada_valida(const Grafo *g) {
    if (g == NULL || g->n < 0 || g->n_usuarios < 0 ||
        g->n_produtos < 0 || g->n_usuarios > g->n ||
        g->n_produtos != g->n - g->n_usuarios ||
        (g->tipo != LISTA && g->tipo != MATRIZ)) {
        return 0;
    }

    if (g->n > 0 && ((g->tipo == LISTA && g->lista == NULL) ||
                     (g->tipo == MATRIZ && g->matriz == NULL))) {
        return 0;
    }
    return 1;
}

static GrafoSimilaridade *criar_resultado(int vertices, int k,
                                         CriterioSimilaridade criterio) {
    size_t n = (size_t)vertices;
    if (vertices < 0 || (n > 0 && n > SIZE_MAX / n)) {
        return NULL;
    }

    GrafoSimilaridade *similaridade = calloc(1, sizeof(GrafoSimilaridade));
    if (similaridade == NULL) {
        return NULL;
    }
    similaridade->n = vertices;
    similaridade->k = k;
    similaridade->criterio = criterio;

    if (n == 0) {
        return similaridade;
    }

    similaridade->matriz = calloc(n * n, sizeof(char));
    if (similaridade->matriz == NULL) {
        similaridade_liberar(similaridade);
        return NULL;
    }

    return similaridade;
}

/* Em falha, libera as duas alocacoes e deixa as saidas como NULL. */
static int carregar_compras(const Grafo *g, char **compras, int **quantidades) {
    size_t n = (size_t)g->n_usuarios;
    size_t produtos = (size_t)g->n_produtos;
    *compras = NULL;
    *quantidades = NULL;
    if (n == 0 || produtos == 0 || produtos > SIZE_MAX / n ||
        n > SIZE_MAX / sizeof(int)) {
        return 0;
    }

    /* Uma celula por compra distinta: repeticoes na lista nao aumentam a conta. */
    *compras = calloc(n * produtos, sizeof(char));
    *quantidades = calloc(n, sizeof(int));
    if (*compras == NULL || *quantidades == NULL ||
        !preencher_compras(g, *compras, *quantidades)) {
        free(*quantidades);
        free(*compras);
        *quantidades = NULL;
        *compras = NULL;
        return 0;
    }
    return 1;
}

static int registrar_aresta(GrafoSimilaridade *g, int u, int v) {
    if (g->m == LONG_MAX) {
        return 0;
    }
    g->matriz[(size_t)u * g->n + v] = 1;
    g->matriz[(size_t)v * g->n + u] = 1;
    g->m++;
    return 1;
}

GrafoSimilaridade *construir_similaridade_limiar(const Grafo *g, int k) {
    if (k <= 0 || !entrada_valida(g)) {
        return NULL;
    }
    GrafoSimilaridade *similaridade = criar_resultado(g->n_usuarios, k,
                                                      SIMILARIDADE_LIMIAR);
    if (similaridade == NULL || g->n_usuarios < 2 || k > g->n_produtos) {
        return similaridade;
    }

    char *compras;
    int *quantidades;
    if (!carregar_compras(g, &compras, &quantidades)) {
        similaridade_liberar(similaridade);
        return NULL;
    }

    size_t produtos = (size_t)g->n_produtos;
    for (int u = 0; u < g->n_usuarios; u++) {
        if (quantidades[u] < k) {
            continue;
        }
        const char *compras_u = compras + (size_t)u * produtos;

        for (int v = u + 1; v < g->n_usuarios; v++) {
            if (quantidades[v] < k) {
                continue;
            }
            const char *compras_v = compras + (size_t)v * produtos;
            int comuns = 0;

            for (int p = 0; p < g->n_produtos; p++) {
                if (compras_u[p] && compras_v[p]) {
                    comuns++;
                    if (comuns >= k) {
                        if (!registrar_aresta(similaridade, u, v)) {
                            goto erro;
                        }
                        break;
                    }
                }
            }
        }
    }

    free(quantidades);
    free(compras);
    return similaridade;

erro:
    free(quantidades);
    free(compras);
    similaridade_liberar(similaridade);
    return NULL;
}

GrafoSimilaridade *construir_similaridade_exata_10(const Grafo *g) {
    if (!entrada_valida(g)) {
        return NULL;
    }
    if (g->n_usuarios == 0 || g->n_produtos < 10) {
        return criar_resultado(0, 10, SIMILARIDADE_EXATA_10);
    }

    char *compras;
    int *quantidades;
    if (!carregar_compras(g, &compras, &quantidades)) {
        return NULL;
    }

    int elegiveis = 0;
    for (int u = 0; u < g->n_usuarios; u++) {
        if (quantidades[u] == 10) {
            elegiveis++;
        }
    }

    GrafoSimilaridade *similaridade = criar_resultado(elegiveis, 10,
                                                      SIMILARIDADE_EXATA_10);
    if (similaridade == NULL) {
        goto erro;
    }

    if (elegiveis > 0) {
        /* carregar_compras ja verificou n_usuarios * sizeof(int). */
        similaridade->usuarios_originais = malloc((size_t)elegiveis * sizeof(int));
        if (similaridade->usuarios_originais == NULL) {
            goto erro;
        }
        int local = 0;
        for (int u = 0; u < g->n_usuarios; u++) {
            if (quantidades[u] == 10) {
                similaridade->usuarios_originais[local++] = u;
            }
        }
    }

    size_t produtos = (size_t)g->n_produtos;
    for (int u = 0; u < elegiveis; u++) {
        int original_u = similaridade->usuarios_originais[u];
        const char *compras_u = compras + (size_t)original_u * produtos;
        for (int v = u + 1; v < elegiveis; v++) {
            int original_v = similaridade->usuarios_originais[v];
            const char *compras_v = compras + (size_t)original_v * produtos;
            if (memcmp(compras_u, compras_v, produtos) == 0) {
                if (!registrar_aresta(similaridade, u, v)) {
                    goto erro;
                }
            }
        }
    }

    free(quantidades);
    free(compras);
    return similaridade;

erro:
    free(quantidades);
    free(compras);
    similaridade_liberar(similaridade);
    return NULL;
}

GrafoSimilaridade *construir_similaridade(const Grafo *g, int k) {
    return construir_similaridade_limiar(g, k);
}

int similaridade_usuario_original(const GrafoSimilaridade *g, int u) {
    if (g == NULL || u < 0 || u >= g->n) {
        return -1;
    }
    return g->usuarios_originais == NULL ? u : g->usuarios_originais[u];
}

void similaridade_liberar(GrafoSimilaridade *g) {
    if (g == NULL) {
        return;
    }
    free(g->matriz);
    free(g->usuarios_originais);
    free(g);
}

int similaridade_tem_aresta(const GrafoSimilaridade *g, int u, int v) {
    if (g == NULL || u < 0 || v < 0 || u >= g->n || v >= g->n) {
        return -1;
    }
    return g->matriz[(size_t)u * g->n + v];
}

int similaridade_grau(const GrafoSimilaridade *g, int u) {
    if (g == NULL || u < 0 || u >= g->n) {
        return -1;
    }
    int grau = 0;
    for (int v = 0; v < g->n; v++) {
        grau += g->matriz[(size_t)u * g->n + v] != 0;
    }
    return grau;
}

double similaridade_densidade(const GrafoSimilaridade *g) {
    if (g == NULL || g->n < 2) {
        return 0.0;
    }
    return 2.0 * g->m / ((double)g->n * (g->n - 1));
}
