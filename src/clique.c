#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "clique.h"
#include "tempo.h"

typedef struct {
    const GrafoSimilaridade *g;
    ResultadoClique *resultado;
    int *atual;
    int *candidatos;                 /* Uma linha independente por profundidade. */
} BuscaClique;

static int entrada_valida(const GrafoSimilaridade *g) {
    return g != NULL && g->n >= 0 && (g->n == 0 || g->matriz != NULL);
}

/* Ordem crescente: a busca retira primeiro os candidatos de maior grau. */
static void ordenar_por_grau(const GrafoSimilaridade *g, int *ordem, int *graus) {
    for (int v = 0; v < g->n; v++) {
        ordem[v] = v;
        graus[v] = similaridade_grau(g, v);
    }
    for (int i = 1; i < g->n; i++) {
        int v = ordem[i];
        int j = i;
        while (j > 0 && (graus[ordem[j - 1]] > graus[v] ||
               (graus[ordem[j - 1]] == graus[v] && ordem[j - 1] > v))) {
            ordem[j] = ordem[j - 1];
            j--;
        }
        ordem[j] = v;
    }
}

static void explorar(BuscaClique *busca, int profundidade, int quantidade) {
    ResultadoClique *r = busca->resultado;
    if (r->estados < ULLONG_MAX) {
        r->estados++;
    }
    if (profundidade > r->tamanho) {
        r->tamanho = profundidade;
        memcpy(r->vertices, busca->atual, (size_t)profundidade * sizeof(int));
    }

    int *candidatos = busca->candidatos + (size_t)profundidade * busca->g->n;
    while (quantidade > 0) {
        /* Mesmo incluindo todos os candidatos, este ramo nao melhora a resposta. */
        if (profundidade + quantidade <= r->tamanho) {
            return;
        }
        int v = candidatos[--quantidade];
        busca->atual[profundidade] = v;
        int *proximos = candidatos + busca->g->n;
        int total = 0;
        for (int i = 0; i < quantidade; i++) {
            if (similaridade_tem_aresta(busca->g, v, candidatos[i]) == 1) {
                proximos[total++] = candidatos[i];
            }
        }
        explorar(busca, profundidade + 1, total);
    }
}

ResultadoClique *clique_maxima_exata(const GrafoSimilaridade *g) {
    if (!entrada_valida(g)) {
        return NULL;
    }
    double inicio = agora_ms();
    size_t n = (size_t)g->n;
    if (n == SIZE_MAX || (n > 0 && n + 1 > SIZE_MAX / n)) {
        return NULL;
    }
    size_t celulas = n * (n + 1);
    if (n > (SIZE_MAX - celulas) / 3) {
        return NULL;
    }
    size_t inteiros = celulas + 3 * n;
    if (inteiros > (SIZE_MAX - sizeof(ResultadoClique)) / sizeof(int)) {
        return NULL;
    }
    size_t bytes = sizeof(ResultadoClique) + inteiros * sizeof(int);
    if ((uintmax_t)bytes > (uintmax_t)LONG_MAX) {
        return NULL;
    }

    ResultadoClique *r = calloc(1, sizeof(ResultadoClique));
    if (r == NULL) {
        return NULL;
    }
    r->memoria_bytes = (long)bytes;
    if (n == 0) {
        r->tempo_ms = agora_ms() - inicio;
        return r;
    }

    r->vertices = malloc(n * sizeof(int));
    int *atual = malloc(n * sizeof(int));
    int *graus = malloc(n * sizeof(int));
    int *candidatos = malloc(celulas * sizeof(int));
    if (r->vertices == NULL || atual == NULL || graus == NULL || candidatos == NULL) {
        free(candidatos);
        free(graus);
        free(atual);
        clique_liberar(r);
        return NULL;
    }
    ordenar_por_grau(g, candidatos, graus);
    BuscaClique busca = {g, r, atual, candidatos};
    explorar(&busca, 0, g->n);
    free(candidatos);
    free(graus);
    free(atual);
    r->tempo_ms = agora_ms() - inicio;
    return r;
}

ResultadoClique *clique_gulosa(const GrafoSimilaridade *g) {
    if (!entrada_valida(g)) {
        return NULL;
    }
    double inicio = agora_ms();
    size_t n = (size_t)g->n;
    if (n > (SIZE_MAX - sizeof(ResultadoClique)) / sizeof(int) / 4) {
        return NULL;
    }
    size_t bytes = sizeof(ResultadoClique) + 4 * n * sizeof(int);
    if ((uintmax_t)bytes > (uintmax_t)LONG_MAX) {
        return NULL;
    }
    ResultadoClique *r = calloc(1, sizeof(ResultadoClique));
    if (r == NULL) {
        return NULL;
    }
    r->memoria_bytes = (long)bytes;
    if (n == 0) {
        r->tempo_ms = agora_ms() - inicio;
        return r;
    }

    r->vertices = malloc(n * sizeof(int));
    int *atual = malloc(n * sizeof(int));
    int *ordem = malloc(n * sizeof(int));
    int *graus = malloc(n * sizeof(int));
    if (r->vertices == NULL || atual == NULL || ordem == NULL || graus == NULL) {
        free(graus);
        free(ordem);
        free(atual);
        clique_liberar(r);
        return NULL;
    }
    ordenar_por_grau(g, ordem, graus);
    for (int inicio_clique = g->n; inicio_clique > 0; inicio_clique--) {
        int semente = ordem[inicio_clique - 1];
        if (graus[semente] + 1 <= r->tamanho) {
            continue;
        }
        int tamanho = 1;
        atual[0] = semente;
        for (int i = g->n; i > 0; i--) {
            int v = ordem[i - 1];
            if (v == semente) {
                continue;
            }
            if (r->estados < ULLONG_MAX) {
                r->estados++;
            }
            int membro = 0;
            while (membro < tamanho &&
                   similaridade_tem_aresta(g, v, atual[membro]) == 1) {
                membro++;
            }
            if (membro == tamanho) {
                atual[tamanho++] = v;
            }
        }
        if (tamanho > r->tamanho) {
            r->tamanho = tamanho;
            memcpy(r->vertices, atual, (size_t)tamanho * sizeof(int));
        }
        if (r->tamanho == g->n) {
            break;
        }
    }
    free(graus);
    free(ordem);
    free(atual);
    r->tempo_ms = agora_ms() - inicio;
    return r;
}

void clique_liberar(ResultadoClique *resultado) {
    if (resultado == NULL) {
        return;
    }
    free(resultado->vertices);
    free(resultado);
}
