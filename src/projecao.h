#ifndef PROJECAO_H
#define PROJECAO_H

#include "grafo.h"
#include "grafo_ponderado.h"

/* Projeta um grafo bipartido LISTA ou MATRIZ, sem modificar o original.
 * O produto original n_usuarios + p recebe o indice local p.
 * Cada peso conta os usuarios distintos que compraram os dois produtos.
 * Retorna NULL para entrada invalida, falha de memoria ou erro ao somar pesos.
 * O chamador deve liberar o resultado com grafo_ponderado_liberar(). */
GrafoPonderado *projetar_produtos(const Grafo *g);

#endif
