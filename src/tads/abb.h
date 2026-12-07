#ifndef ABB_H
#define ABB_H

#include "posicoes.h"
#include <stdio.h>

typedef struct abb_ ABB;

ABB *abb_criar(void);
void abb_apagar(ABB *arvore);
bool abb_inserir(ABB *arvore, const char *chave, off_t offset);
POSICOES *abb_buscar(ABB *arvore, const char *chave);
int abb_altura(const ABB *arvore);
long abb_distintas(const ABB *arvore);
long abb_comparacoes(const ABB *arvore);
long abb_rotacoes(const ABB *arvore);
long abb_recores(const ABB *arvore);
bool abb_salvar(const ABB *arvore, FILE *arquivo);
bool abb_carregar(ABB *arvore, FILE *arquivo);

#endif
