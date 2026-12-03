#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "clique.h"
#include "leitura.h"

static GrafoSimilaridade *criar_teste(int n) {
    GrafoSimilaridade *g = calloc(1, sizeof(GrafoSimilaridade));
    assert(g != NULL);
    g->n = n;
    g->k = 1;
    g->criterio = SIMILARIDADE_LIMIAR;
    if (n > 0) {
        g->matriz = calloc((size_t)n * n, 1);
        assert(g->matriz != NULL);
    }
    return g;
}

static void adicionar(GrafoSimilaridade *g, int u, int v) {
    assert(u != v && !g->matriz[(size_t)u * g->n + v]);
    g->matriz[(size_t)u * g->n + v] = 1;
    g->matriz[(size_t)v * g->n + u] = 1;
    g->m++;
}

static void validar(const GrafoSimilaridade *g, const ResultadoClique *r) {
    assert(r != NULL && r->tamanho >= 0 && r->tamanho <= g->n);
    assert(r->tempo_ms >= 0.0 && r->memoria_bytes > 0);
    for (int i = 0; i < r->tamanho; i++) {
        assert(r->vertices[i] >= 0 && r->vertices[i] < g->n);
        for (int j = i + 1; j < r->tamanho; j++) {
            assert(r->vertices[i] != r->vertices[j]);
            assert(similaridade_tem_aresta(g, r->vertices[i], r->vertices[j]) == 1);
        }
    }
}

static void conferir(GrafoSimilaridade *g, int esperado) {
    size_t bytes = (size_t)g->n * g->n;
    char *antes = bytes > 0 ? malloc(bytes) : NULL;
    assert(bytes == 0 || antes != NULL);
    if (bytes > 0) {
        memcpy(antes, g->matriz, bytes);
    }
    ResultadoClique *r = clique_maxima_exata(g);
    validar(g, r);
    assert(r->tamanho == esperado);
    assert(g->n == 0 || r->estados > 0);
    ResultadoClique *gulosa = clique_gulosa(g);
    validar(g, gulosa);
    assert(gulosa->tamanho <= r->tamanho);
    assert(g->n == 0 || gulosa->tamanho >= 1);
    if (esperado == g->n || esperado <= 1) {
        assert(gulosa->tamanho == esperado);
    }
    clique_liberar(gulosa);
    if (bytes > 0) {
        assert(memcmp(antes, g->matriz, bytes) == 0);
    }
    free(antes);
    clique_liberar(r);
    similaridade_liberar(g);
}

static void testar_casos_conhecidos(void) {
    GrafoSimilaridade *g = criar_teste(5);
    adicionar(g, 0, 1); adicionar(g, 0, 2); adicionar(g, 1, 2);
    adicionar(g, 2, 3); adicionar(g, 3, 4);
    conferir(g, 3);

    g = criar_teste(4);
    for (int u = 0; u < 4; u++) {
        for (int v = u + 1; v < 4; v++) {
            adicionar(g, u, v);
        }
    }
    conferir(g, 4);
    conferir(criar_teste(4), 1);
    conferir(criar_teste(1), 1);
    conferir(criar_teste(0), 0);

    g = criar_teste(6);
    adicionar(g, 0, 1); adicionar(g, 0, 2); adicionar(g, 1, 2);
    adicionar(g, 3, 4); adicionar(g, 3, 5); adicionar(g, 4, 5);
    conferir(g, 3);
    assert(clique_maxima_exata(NULL) == NULL);
    assert(clique_gulosa(NULL) == NULL);
    GrafoSimilaridade invalido = {0};
    invalido.n = -1;
    assert(clique_maxima_exata(&invalido) == NULL);
    assert(clique_gulosa(&invalido) == NULL);
    invalido.n = 1;
    assert(clique_maxima_exata(&invalido) == NULL);
    assert(clique_gulosa(&invalido) == NULL);
    clique_liberar(NULL);
}

static void testar_gulosa_triangulo(void) {
    GrafoSimilaridade *g = criar_teste(5);
    adicionar(g, 0, 1); adicionar(g, 0, 2); adicionar(g, 1, 2);
    adicionar(g, 2, 3); adicionar(g, 3, 4);
    ResultadoClique *r = clique_gulosa(g);
    validar(g, r);
    assert(r->tamanho == 3);
    clique_liberar(r);
    similaridade_liberar(g);
}

/* Oraculo independente: enumera todos os subconjuntos em grafos de 5 vertices. */
static int oraculo(const GrafoSimilaridade *g) {
    int melhor = 0;
    for (unsigned mascara = 0; mascara < (1u << g->n); mascara++) {
        int tamanho = 0, valido = 1;
        for (int u = 0; u < g->n; u++) {
            if (!(mascara & (1u << u))) {
                continue;
            }
            tamanho++;
            for (int v = u + 1; v < g->n; v++) {
                if ((mascara & (1u << v)) && !g->matriz[u * g->n + v]) {
                    valido = 0;
                }
            }
        }
        if (valido && tamanho > melhor) {
            melhor = tamanho;
        }
    }
    return melhor;
}

static void testar_todos_os_grafos_de_cinco_vertices(void) {
    for (unsigned mascara = 0; mascara < 1024; mascara++) {
        GrafoSimilaridade *g = criar_teste(5);
        unsigned bit = 0;
        for (int u = 0; u < 5; u++) {
            for (int v = u + 1; v < 5; v++, bit++) {
                if (mascara & (1u << bit)) {
                    adicionar(g, u, v);
                }
            }
        }
        conferir(g, oraculo(g));
    }
}

static void testar_dataset(void) {
    Grafo *original = ler_dataset("dados", LISTA);
    assert(original != NULL);
    GrafoSimilaridade *oficial = construir_similaridade_exata_10(original);
    assert(oficial != NULL && oficial->n == 135 && oficial->m == 0);
    ResultadoClique *r = clique_maxima_exata(oficial);
    validar(oficial, r);
    assert(r->tamanho == 1);
    printf("Oficial exato 10: V=%d E=%ld clique=%d estados=%llu tempo_ms=%.6f\n",
           oficial->n, oficial->m, r->tamanho, r->estados, r->tempo_ms);
    ResultadoClique *gulosa = clique_gulosa(oficial);
    validar(oficial, gulosa);
    assert(gulosa->tamanho == 1);
    printf("Oficial exato 10, gulosa: clique=%d tempo_ms=%.6f\n",
           gulosa->tamanho, gulosa->tempo_ms);
    clique_liberar(gulosa);
    clique_liberar(r);
    similaridade_liberar(oficial);

    GrafoSimilaridade *auxiliar = construir_similaridade_limiar(original, 10);
    assert(auxiliar != NULL && auxiliar->n == 1500 && auxiliar->m == 23);
    r = clique_maxima_exata(auxiliar);
    validar(auxiliar, r);
    printf("Auxiliar limiar K=10: V=%d E=%ld clique=%d estados=%llu tempo_ms=%.6f\n",
           auxiliar->n, auxiliar->m, r->tamanho, r->estados, r->tempo_ms);
    gulosa = clique_gulosa(auxiliar);
    validar(auxiliar, gulosa);
    assert(gulosa->tamanho <= r->tamanho);
    printf("Auxiliar limiar K=10, gulosa: clique=%d tempo_ms=%.6f\n",
           gulosa->tamanho, gulosa->tempo_ms);
    clique_liberar(gulosa);
    clique_liberar(r);
    similaridade_liberar(auxiliar);
    grafo_liberar(original);
}

int main(void) {
    testar_casos_conhecidos();
    testar_gulosa_triangulo();
    testar_todos_os_grafos_de_cinco_vertices();
    puts("Clique exata e gulosa: casos conhecidos e os 1024 grafos de 5 vertices passaram.");
    testar_dataset();
    return 0;
}
