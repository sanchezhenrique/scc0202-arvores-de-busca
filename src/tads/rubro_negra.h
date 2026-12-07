#ifndef RUBRO_NEGRA_H
#define RUBRO_NEGRA_H

#include <sys/types.h>
#include <stdbool.h>

typedef struct rubro_negra_ RUBRO_NEGRA;

bool rubro_negra_inserir(RUBRO_NEGRA *arvore, const char *chave, off_t offset);

#endif
