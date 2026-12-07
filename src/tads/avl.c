#include "avl.h"
#include "interno/estrutura.h"

static int fator_balanceamento(const NO *no) {
  return (no->esquerda ? no->esquerda->altura : 0) -
         (no->direita ? no->direita->altura : 0);
}

static void rebalancear_avl(DADOS_ARVORE *arvore, NO *no) {
  NO *ancestral = no->pai;

  while (ancestral != NULL) {
    atualizar_altura(ancestral);
    if (fator_balanceamento(ancestral) > 1) {
      if (fator_balanceamento(ancestral->esquerda) < 0) {
        rotacionar_esquerda(arvore, ancestral->esquerda);
      }
      ancestral = rotacionar_direita(arvore, ancestral);
    } else if (fator_balanceamento(ancestral) < -1) {
      if (fator_balanceamento(ancestral->direita) > 0) {
        rotacionar_direita(arvore, ancestral->direita);
      }
      ancestral = rotacionar_esquerda(arvore, ancestral);
    }
    ancestral = ancestral->pai;
  }
}

bool avl_inserir(AVL *arvore, const char *chave, long offset) {
  NO *novo;
  if (arvore == NULL || !inserir_no(&arvore->dados, chave, offset, &novo)) {
    return false;
  }
  if (novo != NULL) {
    rebalancear_avl(&arvore->dados, novo);
  }
  return true;
}
