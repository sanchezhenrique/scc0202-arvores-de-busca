#ifndef ARVORE_H
#define ARVORE_H

#include <sys/types.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct arvore_ ARVORE;
#include "posicoes.h"

/* O TAD guarda uma chave por nó e associa a ela todos os offsets encontrados. */
ARVORE *arvore_criar(const char *tipo);
void arvore_apagar(ARVORE **arvore);
bool arvore_inserir(ARVORE *arvore, const char *chave, off_t offset);
POSICOES *arvore_buscar(ARVORE *arvore, const char *chave);
long arvore_comparacoes(const ARVORE *arvore);
long arvore_rotacoes(const ARVORE *arvore);
long arvore_recores(const ARVORE *arvore);
int arvore_altura(const ARVORE *arvore);
long arvore_distintas(const ARVORE *arvore);
const char *arvore_tipo(const ARVORE *arvore);
bool arvore_salvar(FILE *arquivo, const ARVORE *arvore);
bool arvore_carregar(FILE *arquivo, ARVORE *arvore);
#endif
