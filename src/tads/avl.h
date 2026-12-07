#ifndef AVL_H
#define AVL_H

#include <sys/types.h>
#include <stdbool.h>

typedef struct avl_ AVL;

bool avl_inserir(AVL *arvore, const char *chave, off_t offset);

#endif
