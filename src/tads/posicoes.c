#include "posicoes.h"
#include <stdlib.h>

struct posicao_ {
  off_t offset;
  POSICAO *proxima;
};

bool posicoes_anexar(POSICOES *lista, off_t offset) {
  POSICAO *posicao = malloc(sizeof(*posicao));
  if (posicao == NULL) {
    return false;
  }
  posicao->offset = offset;
  posicao->proxima = NULL;
  if (lista->fim == NULL) {
    lista->inicio = posicao;
  } else {
    lista->fim->proxima = posicao;
  }
  lista->fim = posicao;
  lista->quantidade++;
  return true;
}

long posicoes_contar(const POSICOES *lista) {
  return lista == NULL ? 0 : lista->quantidade;
}

POSICAO *posicoes_consultar(POSICOES *lista) {
  if (lista == NULL || lista->consultada) {
    return NULL;
  }
  lista->consultada = true;
  return lista->inicio;
}

void posicoes_liberar(POSICOES *lista) {
  while (lista->inicio != NULL) {
    POSICAO *seguinte = lista->inicio->proxima;
    free(lista->inicio);
    lista->inicio = seguinte;
  }
  *lista = (POSICOES){0};
}

off_t posicao_offset(const POSICAO *posicao) {
  return posicao == NULL ? -1 : posicao->offset;
}

POSICAO *posicao_proxima(const POSICAO *posicao) {
  return posicao == NULL ? NULL : posicao->proxima;
}

