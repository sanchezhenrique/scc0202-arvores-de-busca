#ifndef ESTRUTURA_INTERNA_H
#define ESTRUTURA_INTERNA_H

#include "../arvore.h"

struct posicao_ {
  long offset;
  POSICAO *proxima;
};

struct no_ {
  char *chave;
  POSICAO *posicoes;
  POSICAO *fim;
  NO *esquerda;
  NO *direita;
  NO *pai;
  int altura;
  bool vermelho;
  bool consultado;
};

typedef struct {
  NO *raiz;
  long comparacoes;
  long rotacoes;
  long alteracoes_cor;
  long chaves_distintas;
} DADOS_ARVORE;

struct abb_ {
  DADOS_ARVORE dados;
};

struct avl_ {
  DADOS_ARVORE dados;
};

struct rubro_negra_ {
  DADOS_ARVORE dados;
};

void atualizar_altura(NO *no);
NO *rotacionar_esquerda(DADOS_ARVORE *dados, NO *no);
NO *rotacionar_direita(DADOS_ARVORE *dados, NO *no);
bool inserir_no(DADOS_ARVORE *dados, const char *chave, long offset, NO **novo);
NO *buscar_no(DADOS_ARVORE *dados, const char *chave);

#endif
