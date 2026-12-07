#ifndef AVL_H
#define AVL_H

#include <stdbool.h>

typedef struct avl_ AVL;

bool avl_inserir(AVL *arvore, const char *chave, long offset);

#endif
