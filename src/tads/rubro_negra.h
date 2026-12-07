#ifndef RUBRO_NEGRA_H
#define RUBRO_NEGRA_H

#include <stdbool.h>

typedef struct rubro_negra_ RUBRO_NEGRA;

bool rubro_negra_inserir(RUBRO_NEGRA *arvore, const char *chave, long offset);

#endif
