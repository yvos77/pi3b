#ifndef GRAFO_PONDERADO_H
#define GRAFO_PONDERADO_H

/* Grafo nao direcionado, sem lacos, com produtos nos indices de 0 a n - 1.
 * A matriz e simetrica: peso(u, v) == peso(v, u).
 * Peso zero indica ausencia de aresta; pesos positivos indicam arestas.
 * A diagonal permanece zerada. */
typedef struct {
    int  n;       /* Quantidade de vertices (produtos). */
    long m;       /* Quantidade de arestas distintas, contadas uma unica vez. */
    int *pesos;   /* Matriz contigua n x n; indice da celula: u * n + v. */
} GrafoPonderado;

/* Cria um grafo com n >= 0, sem arestas e com pesos zerados.
 * Para n == 0, pesos e NULL. Retorna NULL para n invalido, tamanho de
 * alocacao nao representavel ou falha de memoria. */
GrafoPonderado *grafo_ponderado_criar(int n);

/* Libera a matriz e a estrutura. Aceita NULL. */
void grafo_ponderado_liberar(GrafoPonderado *g);

/* Soma incremento > 0 ao peso de (u, v) e (v, u), com u != v.
 * Incrementa m apenas quando o peso anterior era zero.
 * Retorna 1 em sucesso; retorna 0, sem alterar o grafo, para argumentos
 * invalidos (incluindo g == NULL ou indices fora de [0, n)) ou overflow. */
int grafo_ponderado_incrementar_peso(GrafoPonderado *g, int u, int v,
                                    int incremento);

/* Retorna o peso, zero para ausencia de aresta (inclusive na diagonal),
 * ou -1 para g == NULL ou indices invalidos. */
int grafo_ponderado_peso(const GrafoPonderado *g, int u, int v);

/* Retorna a quantidade de vertices; zero para g == NULL. */
int grafo_ponderado_num_vertices(const GrafoPonderado *g);

/* Retorna a quantidade de arestas distintas; zero para g == NULL. */
long grafo_ponderado_num_arestas(const GrafoPonderado *g);

/* Estima sizeof(GrafoPonderado) + n * n * sizeof(int), em bytes,
 * sem incluir custos internos do alocador. Retorna zero para g == NULL. */
long grafo_ponderado_memoria_bytes(const GrafoPonderado *g);

#endif
