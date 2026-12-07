#include "rubro_negra.h"
#include "interno/estrutura.h"

static bool no_vermelho(const NO *no) {
  return no != NULL && ((const NO_RN *)no)->vermelho;
}

static void definir_cor(DADOS_ARVORE *arvore, NO *no, bool vermelho) {
  if (no != NULL && ((NO_RN *)no)->vermelho != vermelho) {
    ((NO_RN *)no)->vermelho = vermelho;
    arvore->alteracoes_cor++;
  }
}

static void ajustar_cores(DADOS_ARVORE *dados, NO *no) {
  while (no != NULL) {
    if (no_vermelho(no->direita) && !no_vermelho(no->esquerda)) {
      NO *topo = rotacionar_esquerda(dados, no);
      definir_cor(dados, topo, ((NO_RN *)no)->vermelho);
      definir_cor(dados, no, true);
      no = topo;
    }
    if (no_vermelho(no->esquerda) && no_vermelho(no->esquerda->esquerda)) {
      NO *topo = rotacionar_direita(dados, no);
      definir_cor(dados, topo, ((NO_RN *)no)->vermelho);
      definir_cor(dados, no, true);
      no = topo;
    }
    if (no_vermelho(no->esquerda) && no_vermelho(no->direita)) {
      definir_cor(dados, no, !((NO_RN *)no)->vermelho);
      definir_cor(dados, no->esquerda, false);
      definir_cor(dados, no->direita, false);
    }
    atualizar_altura(no);
    no = no->pai;
  }
  definir_cor(dados, dados->raiz, false);
}
bool rubro_negra_inserir(RUBRO_NEGRA *arvore, const char *chave, off_t offset) {
  NO *novo;
  if (arvore == NULL || !inserir_no(&arvore->dados, chave, offset, &novo)) {
    return false;
  }
  if (novo != NULL) {
    ajustar_cores(&arvore->dados, novo);
  }
  return true;
}
