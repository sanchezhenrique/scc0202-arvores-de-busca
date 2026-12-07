#ifndef ABB_H
#define ABB_H

#include <sys/types.h>
#include <stdbool.h>

typedef struct abb_ ABB;

bool abb_inserir(ABB *arvore, const char *chave, off_t offset);

#endif
