#include "avl.h"
#include "../texto.h"
#include <stdlib.h>

typedef struct no_avl {
  char *chave;
  POSICOES posicoes;
  struct no_avl *esquerda, *direita, *pai;
  int altura;
} NO;

struct avl_ {
  NO *raiz;
  long chaves_distintas;
  long comparacoes;
  long rotacoes;
};

AVL *avl_criar(void) {
  return calloc(1, sizeof(AVL));
}

static NO *no_criar(const char *chave, off_t offset) {
  NO *no = calloc(1, sizeof(*no));
  if (no == NULL) {
    return NULL;
  }
  no->chave = malloc(texto_tamanho(chave) + 1);
  if (no->chave == NULL || !posicoes_anexar(&no->posicoes, offset)) {
    free(no->chave);
    free(no);
    return NULL;
  }
  texto_copiar(no->chave, chave);
  no->altura = 1;
  return no;
}

static int altura_balanceada(const NO *no) {
  return no == NULL ? 0 : no->altura;
}

static void atualizar_altura(NO *no) {
  int altura_esquerda;
  int altura_direita;

  if (no == NULL) {
    return;
  }
  altura_esquerda = altura_balanceada(no->esquerda);
  altura_direita = altura_balanceada(no->direita);
  no->altura = (altura_esquerda > altura_direita ? altura_esquerda :
                altura_direita) + 1;
}

static NO *rotacionar_esquerda(AVL *arvore, NO *no) {
  NO *novo_topo = no->direita;
  NO *ancestral = no->pai;

  no->direita = novo_topo->esquerda;
  if (novo_topo->esquerda != NULL) {
    novo_topo->esquerda->pai = no;
  }
  novo_topo->pai = ancestral;
  if (ancestral == NULL) {
    arvore->raiz = novo_topo;
  } else if (no == ancestral->esquerda) {
    ancestral->esquerda = novo_topo;
  } else {
    ancestral->direita = novo_topo;
  }
  novo_topo->esquerda = no;
  no->pai = novo_topo;
  atualizar_altura(no);
  atualizar_altura(novo_topo);
  arvore->rotacoes++;
  return novo_topo;
}

static NO *rotacionar_direita(AVL *arvore, NO *no) {
  NO *novo_topo = no->esquerda;
  NO *ancestral = no->pai;

  no->esquerda = novo_topo->direita;
  if (novo_topo->direita != NULL) {
    novo_topo->direita->pai = no;
  }
  novo_topo->pai = ancestral;
  if (ancestral == NULL) {
    arvore->raiz = novo_topo;
  } else if (no == ancestral->direita) {
    ancestral->direita = novo_topo;
  } else {
    ancestral->esquerda = novo_topo;
  }
  novo_topo->direita = no;
  no->pai = novo_topo;
  atualizar_altura(no);
  atualizar_altura(novo_topo);
  arvore->rotacoes++;
  return novo_topo;
}

static bool inserir_no(AVL *arvore, const char *chave, off_t offset, NO **inserido) {
  NO *pai = NULL;
  NO *atual;
  NO *novo;
  int comparacao = 0;

  if (arvore == NULL || chave == NULL || offset < 0) {
    return false;
  }
  *inserido = NULL;
  atual = arvore->raiz;
  while (atual != NULL) {
    pai = atual;
    comparacao = texto_comparar(chave, atual->chave);
    arvore->comparacoes++;
    if (comparacao == 0) {
      return posicoes_anexar(&atual->posicoes, offset);
    }
    atual = comparacao < 0 ? atual->esquerda : atual->direita;
  }
  novo = no_criar(chave, offset);
  if (novo == NULL) {
    return false;
  }
  novo->pai = pai;
  if (pai == NULL) {
    arvore->raiz = novo;
  } else if (comparacao < 0) {
    pai->esquerda = novo;
  } else {
    pai->direita = novo;
  }
  arvore->chaves_distintas++;
  *inserido = novo;
  return true;
}

static int fator_balanceamento(const NO *no) {
  return altura_balanceada(no->esquerda) - altura_balanceada(no->direita);
}

static void rebalancear_avl(AVL *arvore, NO *no) {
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

bool avl_inserir(AVL *arvore, const char *chave, off_t offset) {
  NO *novo;
  if (arvore == NULL || !inserir_no(arvore, chave, offset, &novo)) {
    return false;
  }
  if (novo != NULL) {
    rebalancear_avl(arvore, novo);
  }
  return true;
}

POSICOES *avl_buscar(AVL *arvore, const char *chave) {
  NO *atual;

  if (arvore == NULL || chave == NULL) {
    return NULL;
  }
  atual = arvore->raiz;
  while (atual != NULL) {
    int comparacao = texto_comparar(chave, atual->chave);

    arvore->comparacoes++;
    if (comparacao == 0) {
      return &atual->posicoes;
    }
    atual = comparacao < 0 ? atual->esquerda : atual->direita;
  }
  return NULL;
}

static void apagar_no(NO *no) {
  /* Usa os ponteiros para pai para liberar em pós-ordem, sem recursão. */
  while (no != NULL) {
    if (no->esquerda != NULL) {
      no = no->esquerda;
    } else if (no->direita != NULL) {
      no = no->direita;
    } else {
      NO *pai = no->pai;

      if (pai != NULL) {
        if (pai->esquerda == no) {
          pai->esquerda = NULL;
        } else {
          pai->direita = NULL;
        }
      }
      posicoes_liberar(&no->posicoes);
      free(no->chave);
      free(no);
      no = pai;
    }
  }
}

void avl_apagar(AVL *arvore) {
  if (arvore != NULL) {
    apagar_no(arvore->raiz);
    free(arvore);
  }
}

int avl_altura(const AVL *arvore) {
  return arvore == NULL ? 0 : altura_balanceada(arvore->raiz);
}

long avl_distintas(const AVL *arvore) {
  return arvore == NULL ? 0 : arvore->chaves_distintas;
}

long avl_comparacoes(const AVL *arvore) {
  return arvore == NULL ? 0 : arvore->comparacoes;
}

long avl_rotacoes(const AVL *arvore) {
  return arvore == NULL ? 0 : arvore->rotacoes;
}

long avl_recores(const AVL *arvore) {
  (void)arvore;
  return 0;
}

static bool empilhar_no(const NO ***pilha, unsigned long *quantidade,
                        unsigned long *capacidade, const NO *no) {
  if (*quantidade == *capacidade) {
    unsigned long nova_capacidade = *capacidade == 0 ? 32 : *capacidade * 2;
    const NO **nova_pilha = realloc(*pilha,
                                    nova_capacidade * sizeof(NO *));

    if (nova_pilha == NULL) {
      return false;
    }
    *pilha = nova_pilha;
    *capacidade = nova_capacidade;
  }
  (*pilha)[(*quantidade)++] = no;
  return true;
}

/* A pilha explicita mantém a serialização em pré-ordem sem recursão. */
bool avl_salvar(const AVL *arvore, FILE *arquivo) {
  const NO *raiz = arvore == NULL ? NULL : arvore->raiz;
  const NO **pilha = NULL;
  unsigned long quantidade = 0;
  unsigned long capacidade = 0;
  bool sucesso;

  if (arquivo == NULL || arvore == NULL) {
    return false;
  }
  sucesso = empilhar_no(&pilha, &quantidade, &capacidade, raiz);

  while (sucesso && quantidade > 0) {
    const NO *no = pilha[--quantidade];
    unsigned char existe = no != NULL;

    sucesso = fwrite(&existe, 1, 1, arquivo) == 1;
    if (!sucesso || no == NULL) {
      continue;
    }
    {
      unsigned char vermelho = 0;
      int altura = no->altura;
      unsigned long tamanho = (unsigned long)texto_tamanho(no->chave);
      long quantidade_posicoes = posicoes_contar(&no->posicoes);
      POSICAO *posicao;
      sucesso = fwrite(&tamanho, sizeof(tamanho), 1, arquivo) == 1 &&
                fwrite(no->chave, 1, tamanho, arquivo) == tamanho &&
                fwrite(&altura, sizeof(altura), 1, arquivo) == 1 &&
                fwrite(&vermelho, 1, 1, arquivo) == 1 &&
                fwrite(&quantidade_posicoes, sizeof(quantidade_posicoes),
                       1, arquivo) == 1;
      for (posicao = no->posicoes.inicio; sucesso && posicao != NULL;
           posicao = posicao_proxima(posicao)) {
        off_t offset = posicao_offset(posicao);
        sucesso = fwrite(&offset, sizeof(offset),
                         1, arquivo) == 1;
      }
    }
    if (sucesso) {
      sucesso = empilhar_no(&pilha, &quantidade, &capacidade, no->direita) &&
                empilhar_no(&pilha, &quantidade, &capacidade, no->esquerda);
    }
  }
  free(pilha);
  return sucesso;
}

typedef struct {
  NO **destino;
  NO *pai;
} FILHO_PENDENTE;

static bool empilhar_filho(FILHO_PENDENTE **pilha,
                           unsigned long *quantidade,
                           unsigned long *capacidade,
                           NO **destino, NO *pai) {
  if (*quantidade == *capacidade) {
    unsigned long nova_capacidade = *capacidade == 0 ? 32 : *capacidade * 2;
    FILHO_PENDENTE *nova_pilha = realloc(
        *pilha, nova_capacidade * sizeof(FILHO_PENDENTE));

    if (nova_pilha == NULL) {
      return false;
    }
    *pilha = nova_pilha;
    *capacidade = nova_capacidade;
  }
  (*pilha)[*quantidade].destino = destino;
  (*pilha)[*quantidade].pai = pai;
  (*quantidade)++;
  return true;
}

static NO *ler_registro_no(FILE *arquivo, NO *pai, bool *sucesso) {
  unsigned char existe;
  unsigned char vermelho;
  unsigned long tamanho;
  long quantidade;
  long i;
  int altura;
  char *chave;
  NO *no;

  if (fread(&existe, 1, 1, arquivo) != 1) {
    *sucesso = false;
    return NULL;
  }
  if (!existe) {
    return NULL;
  }
  if (fread(&tamanho, sizeof(tamanho), 1, arquivo) != 1 ||
      tamanho == (size_t)-1) {
    *sucesso = false;
    return NULL;
  }
  chave = malloc(tamanho + 1);
  if (chave == NULL) {
    *sucesso = false;
    return NULL;
  }
  if (fread(chave, 1, tamanho, arquivo) != tamanho ||
      fread(&altura, sizeof(altura), 1, arquivo) != 1 ||
      fread(&vermelho, 1, 1, arquivo) != 1 ||
      fread(&quantidade, sizeof(quantidade), 1, arquivo) != 1 ||
      quantidade < 1) {
    free(chave);
    *sucesso = false;
    return NULL;
  }
  chave[tamanho] = '\0';
  no = calloc(1, sizeof(*no));
  if (no == NULL) {
    free(chave);
    *sucesso = false;
    return NULL;
  }
  no->chave = chave;
  no->altura = altura;
  for (i = 0; i < quantidade; i++) {
    off_t offset;
    if (fread(&offset, sizeof(offset), 1, arquivo) != 1 ||
        !posicoes_anexar(&no->posicoes, offset)) {
      *sucesso = false;
      apagar_no(no);
      return NULL;
    }
  }
  no->pai = pai;
  return no;
}

/* Reconstrói os filhos na ordem pré-fixada pelo arquivo, sem recursão. */
bool avl_carregar(AVL *arvore, FILE *arquivo) {
  FILHO_PENDENTE *pilha = NULL;
  unsigned long quantidade = 0;
  unsigned long capacidade = 0;
  bool sucesso = true;
  NO *raiz;

  if (arquivo == NULL || arvore == NULL) {
    return false;
  }
  raiz = ler_registro_no(arquivo, NULL, &sucesso);
  if (sucesso && raiz != NULL) {
    sucesso = empilhar_filho(&pilha, &quantidade, &capacidade,
                             &raiz->direita, raiz) &&
              empilhar_filho(&pilha, &quantidade, &capacidade,
                             &raiz->esquerda, raiz);
  }
  long distintas = raiz != NULL;
  while (sucesso && quantidade > 0) {
    FILHO_PENDENTE filho = pilha[--quantidade];
    NO *no = ler_registro_no(arquivo, filho.pai, &sucesso);

    *filho.destino = no;
    if (sucesso && no != NULL) {
      distintas++;
      sucesso = empilhar_filho(&pilha, &quantidade, &capacidade,
                               &no->direita, no) &&
                empilhar_filho(&pilha, &quantidade, &capacidade,
                               &no->esquerda, no);
    }
  }
  free(pilha);
  if (!sucesso) {
    apagar_no(raiz);
    return false;
  }
  apagar_no(arvore->raiz);
  arvore->raiz = raiz;
  arvore->chaves_distintas = distintas;
  return true;
}
