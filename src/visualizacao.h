#ifndef VISUALIZACAO_H
#define VISUALIZACAO_H

#include "grafo.h"

/* Exporta sem modificar o grafo. Retorna 1 em sucesso e 0 em erro.
 * O diretorio de destino deve existir. */
int exportar_dot(Grafo *g, const char *caminho);

#endif
