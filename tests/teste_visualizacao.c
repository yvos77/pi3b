#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "visualizacao.h"

static void testar_exportacao(int tipo) {
    const char *caminho = "bin/teste_visualizacao.dot";
    Grafo *g = grafo_criar(tipo, 3, 4);
    assert(g != NULL);

    g->rotulo[3] = PADRAO;
    g->rotulo[4] = INTERMEDIARIO;
    g->rotulo[5] = NICHO;
    grafo_add_aresta(g, 0, 3);
    grafo_add_aresta(g, 0, 4);
    grafo_add_aresta(g, 1, 5);

    assert(exportar_dot(g, caminho));

    FILE *f = fopen(caminho, "r");
    assert(f != NULL);
    char conteudo[8192];
    size_t tamanho = fread(conteudo, 1, sizeof(conteudo) - 1, f);
    assert(!ferror(f) && feof(f));
    conteudo[tamanho] = '\0';
    fclose(f);

    assert(strstr(conteudo, "graph compras {\n") != NULL);
    assert(strstr(conteudo, "rankdir=LR;") != NULL);
    assert(strstr(conteudo, "cluster_usuarios") != NULL);
    assert(strstr(conteudo, "cluster_produtos") != NULL);
    assert(strstr(conteudo, "shape=circle, fillcolor=lightblue") != NULL);
    assert(strstr(conteudo, "shape=box") != NULL);
    assert(strstr(conteudo, "U2 [label=\"U2\"];") != NULL);
    assert(strstr(conteudo, "P3 [label=\"P3\", fillcolor=\"lightgray\"];") != NULL);
    assert(strstr(conteudo, "P4 [label=\"P4\", fillcolor=\"gold\"];") != NULL);
    assert(strstr(conteudo, "P5 [label=\"P5\", fillcolor=\"palegreen\"];") != NULL);
    assert(strstr(conteudo, "P6 [label=\"P6\", fillcolor=\"lightgray\"];") != NULL);
    assert(strstr(conteudo, "Legenda:") != NULL);
    assert(strstr(conteudo, ">PADRAO<") != NULL);
    assert(strstr(conteudo, ">INTERMEDIARIO<") != NULL);
    assert(strstr(conteudo, ">NICHO<") != NULL);
    assert(tamanho >= 2 && strcmp(conteudo + tamanho - 2, "}\n") == 0);

    const char *aresta = conteudo;
    int quantidade_arestas = 0;
    while ((aresta = strstr(aresta, " -- ")) != NULL) {
        quantidade_arestas++;
        aresta += 4;
    }
    assert(quantidade_arestas == 3);
    assert(strstr(conteudo, "U0 -- P3;") != NULL);
    assert(strstr(conteudo, "U0 -- P4;") != NULL);
    assert(strstr(conteudo, "U1 -- P5;") != NULL);

    /* Exportar nao altera as compras nem os rotulos existentes. */
    assert(g->n == 7 && g->m == 3);
    assert(grafo_grau(g, 0) == 2 && grafo_grau(g, 2) == 0);
    assert(g->rotulo[3] == PADRAO);
    assert(g->rotulo[4] == INTERMEDIARIO);
    assert(g->rotulo[5] == NICHO);
    assert(!exportar_dot(NULL, caminho));
    assert(!exportar_dot(g, NULL));
    assert(!exportar_dot(g, "."));

    grafo_liberar(g);
    assert(remove(caminho) == 0);
}

int main(void) {
    testar_exportacao(LISTA);
    testar_exportacao(MATRIZ);
    printf("Exportacao DOT: testes passaram para lista e matriz.\n");
    return 0;
}
