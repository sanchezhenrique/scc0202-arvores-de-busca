#include "abb.h"
#include "interno/estrutura.h"

bool abb_inserir(ABB *arvore, const char *chave, long offset) {
  NO *novo;
  if (arvore == NULL || !inserir_no(&arvore->dados, chave, offset, &novo)) {
    return false;
  }
  if (novo != NULL) {
    novo->vermelho = false;
    for (NO *pai = novo->pai; pai != NULL; pai = pai->pai) {
      atualizar_altura(pai);
    }
  }
  return true;
}
