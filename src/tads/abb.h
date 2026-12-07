#ifndef ABB_H
#define ABB_H

#include <stdbool.h>

typedef struct abb_ ABB;

bool abb_inserir(ABB *arvore, const char *chave, long offset);

#endif
