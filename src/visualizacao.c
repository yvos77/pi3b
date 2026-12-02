#include <stdio.h>
#include <stdlib.h>
#include "visualizacao.h"

static const char *cor_produto(int rotulo) {
    switch (rotulo) {
        case INTERMEDIARIO: return "gold";
        case NICHO: return "palegreen";
        case PADRAO: return "lightgray";
        default: return "lightgray";
    }
}

int exportar_dot(Grafo *g, const char *caminho) {
    if (g == NULL || caminho == NULL) {
        return 0;
    }

    int *vizinhos = NULL;

    if (g->n > 0) {
        vizinhos = malloc((size_t)g->n * sizeof(int));
        if (vizinhos == NULL) {
            return 0;
        }
    }

    FILE *f = fopen(caminho, "w");
    if (f == NULL) {
        free(vizinhos);
        return 0;
    }

    fprintf(f,
            "graph compras {\n"
            "  rankdir=LR;\n"
            "  node [style=filled, fontname=Helvetica];\n"
            "  edge [color=gray];\n"
            "  labelloc=b;\n"
            "  label=<\n"
            "    <TABLE BORDER=\"0\" CELLBORDER=\"1\" CELLSPACING=\"0\">\n"
            "      <TR><TD COLSPAN=\"3\">Legenda: circulos = usuarios; caixas = produtos; arestas = compras</TD></TR>\n"
            "      <TR><TD BGCOLOR=\"lightgray\">PADRAO</TD>"
            "<TD BGCOLOR=\"gold\">INTERMEDIARIO</TD>"
            "<TD BGCOLOR=\"palegreen\">NICHO</TD></TR>\n"
            "    </TABLE>\n"
            "  >;\n"
            "  subgraph cluster_usuarios {\n"
            "    label=\"Usuarios\";\n"
            "    rank=same;\n"
            "    node [shape=circle, fillcolor=lightblue];\n");

    for (int u = 0; u < g->n_usuarios; u++) {
        fprintf(f, "    U%d [label=\"U%d\"];\n", u, u);
    }

    fprintf(f,
            "  }\n"
            "  subgraph cluster_produtos {\n"
            "    label=\"Produtos\";\n"
            "    rank=same;\n"
            "    node [shape=box];\n");

    /* Preserva os indices do dataset, inclusive nas amostras remapeadas. */
    for (int p = g->n_usuarios; p < g->n; p++) {
        fprintf(f, "    P%d [label=\"P%d\", fillcolor=\"%s\"];\n",
                p, p, cor_produto(g->rotulo[p]));
    }

    fprintf(f, "  }\n");

    for (int u = 0; u < g->n; u++) {
        int quantidade = grafo_vizinhos(g, u, vizinhos);

        for (int i = 0; i < quantidade; i++) {
            int v = vizinhos[i];

            /* Cada compra aparece nas duas adjacencias do grafo nao dirigido. */
            if (u < v) {
                fprintf(f, "  %c%d -- %c%d;\n",
                        grafo_eh_usuario(g, u) ? 'U' : 'P', u,
                        grafo_eh_usuario(g, v) ? 'U' : 'P', v);
            }
        }
    }

    fprintf(f, "}\n");

    int sucesso = !ferror(f);
    if (fclose(f) != 0) {
        sucesso = 0;
    }

    free(vizinhos);
    return sucesso;
}
