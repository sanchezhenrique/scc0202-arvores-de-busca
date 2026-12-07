#ifndef AVL_H
#define AVL_H

#include "posicoes.h"
#include <stdio.h>

typedef struct avl_ AVL;

AVL *avl_criar(void);
void avl_apagar(AVL *arvore);
bool avl_inserir(AVL *arvore, const char *chave, off_t offset);
POSICOES *avl_buscar(AVL *arvore, const char *chave);
int avl_altura(const AVL *arvore);
long avl_distintas(const AVL *arvore);
long avl_comparacoes(const AVL *arvore);
long avl_rotacoes(const AVL *arvore);
long avl_recores(const AVL *arvore);
bool avl_salvar(const AVL *arvore, FILE *arquivo);
bool avl_carregar(AVL *arvore, FILE *arquivo);

#endif
