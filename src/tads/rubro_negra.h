#ifndef RUBRO_NEGRA_H
#define RUBRO_NEGRA_H

#include "posicoes.h"
#include <stdio.h>

typedef struct rubro_negra_ RUBRO_NEGRA;

RUBRO_NEGRA *rubro_negra_criar(void);
void rubro_negra_apagar(RUBRO_NEGRA *arvore);
bool rubro_negra_inserir(RUBRO_NEGRA *arvore, const char *chave, off_t offset);
POSICOES *rubro_negra_buscar(RUBRO_NEGRA *arvore, const char *chave);
int rubro_negra_altura(const RUBRO_NEGRA *arvore);
long rubro_negra_distintas(const RUBRO_NEGRA *arvore);
long rubro_negra_comparacoes(const RUBRO_NEGRA *arvore);
long rubro_negra_rotacoes(const RUBRO_NEGRA *arvore);
long rubro_negra_recores(const RUBRO_NEGRA *arvore);
bool rubro_negra_salvar(const RUBRO_NEGRA *arvore, FILE *arquivo);
bool rubro_negra_carregar(RUBRO_NEGRA *arvore, FILE *arquivo);

#endif
