#ifndef ESTRUTURA_INTERNA_H
#define ESTRUTURA_INTERNA_H

#include "../arvore.h"

struct posicao_ {
  off_t offset;
  POSICAO *proxima;
};

struct no_ {
  char *chave;
  POSICAO *posicoes;
  POSICAO *fim;
  NO *esquerda;
  NO *direita;
  NO *pai;
  long quantidade;
  /* A mesma lista só precisa entrar uma vez no vetor de exportação. */
  bool consultado;
};

typedef struct {
  NO no;
  int altura;
} NO_AVL;

typedef struct {
  NO_AVL ramo;
  bool vermelho;
} NO_RN;

typedef enum { TIPO_ABB, TIPO_AVL, TIPO_RN } TIPO_ARVORE;

typedef struct {
  NO *raiz;
  TIPO_ARVORE tipo;
  long comparacoes;
  long rotacoes;
  long alteracoes_cor;
  long chaves_distintas;
} DADOS_ARVORE;

struct abb_ {
  DADOS_ARVORE dados;
  int altura;
};

struct avl_ {
  DADOS_ARVORE dados;
};

struct rubro_negra_ {
  DADOS_ARVORE dados;
};

NO *no_criar(const char *chave, off_t offset, TIPO_ARVORE tipo);
bool anexar_offset(NO *no, off_t offset);
int altura_balanceada(const NO *no);
void atualizar_altura(NO *no);
NO *rotacionar_esquerda(DADOS_ARVORE *dados, NO *no);
NO *rotacionar_direita(DADOS_ARVORE *dados, NO *no);
bool inserir_no(DADOS_ARVORE *dados, const char *chave, off_t offset, NO **novo);
NO *buscar_no(DADOS_ARVORE *dados, const char *chave);

#endif
