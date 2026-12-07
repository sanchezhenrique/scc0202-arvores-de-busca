#ifndef ARVORE_H
#define ARVORE_H

#include <stdbool.h>
#include <stdio.h>

typedef struct arvore_ ARVORE;
typedef struct no_ NO;
typedef struct posicao_ POSICAO;

/* O TAD guarda uma chave por nó e associa a ela todos os offsets encontrados. */
ARVORE *arvore_criar(const char *tipo);
void arvore_apagar(ARVORE **arvore);
bool arvore_inserir(ARVORE *arvore, const char *chave, long offset);
NO *arvore_buscar(ARVORE *arvore, const char *chave);
POSICAO *no_consultar_posicoes(NO *no);
long posicao_offset(const POSICAO *posicao);
POSICAO *posicao_proxima(const POSICAO *posicao);
long arvore_comparacoes(const ARVORE *arvore);
long arvore_rotacoes(const ARVORE *arvore);
long arvore_recores(const ARVORE *arvore);
int arvore_altura(const ARVORE *arvore);
long arvore_distintas(const ARVORE *arvore);
const char *arvore_tipo(const ARVORE *arvore);
NO *arvore_raiz(const ARVORE *arvore);
bool arvore_salvar_no(FILE *arquivo, const NO *no);
bool arvore_carregar(FILE *arquivo, ARVORE *arvore);
#endif
