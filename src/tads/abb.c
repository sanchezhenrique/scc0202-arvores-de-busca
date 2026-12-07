#include "abb.h"
#include "../texto.h"
#include "interno/estrutura.h"

bool abb_inserir(ABB *arvore, const char *chave, off_t offset) {
  if (arvore == NULL || chave == NULL || offset < 0) {
    return false;
  }
  NO **ramo = &arvore->dados.raiz;
  NO *pai = NULL;
  int nivel = 1;
  while (*ramo != NULL) {
    pai = *ramo;
    int ordem = texto_comparar(chave, pai->chave);
    arvore->dados.comparacoes++;
    if (ordem == 0) {
      return anexar_offset(pai, offset);
    }
    ramo = ordem < 0 ? &pai->esquerda : &pai->direita;
    nivel++;
  }
  *ramo = no_criar(chave, offset, TIPO_ABB);
  if (*ramo == NULL) {
    return false;
  }
  (*ramo)->pai = pai;
  arvore->dados.chaves_distintas++;
  if (nivel > arvore->altura) {
    arvore->altura = nivel;
  }
  return true;
}
