#include "rubro_negra.h"
#include "../texto.h"
#include <stdlib.h>

typedef struct no_rubro_negra {
  char *chave;
  POSICOES posicoes;
  struct no_rubro_negra *esquerda, *direita, *pai;
  bool vermelho;
} NO;

struct rubro_negra_ {
  NO *raiz;
  long chaves_distintas;
  long comparacoes;
  long rotacoes;
  long alteracoes_cor;
};

RUBRO_NEGRA *rubro_negra_criar(void) {
  return calloc(1, sizeof(RUBRO_NEGRA));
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
  no->vermelho = true;
  return no;
}

static NO *rotacionar_esquerda(RUBRO_NEGRA *arvore, NO *no) {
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
  arvore->rotacoes++;
  return novo_topo;
}

static NO *rotacionar_direita(RUBRO_NEGRA *arvore, NO *no) {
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
  arvore->rotacoes++;
  return novo_topo;
}

static bool inserir_no(RUBRO_NEGRA *arvore, const char *chave, off_t offset, NO **inserido) {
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

static bool no_vermelho(const NO *no) {
  return no != NULL && no->vermelho;
}

static void definir_cor(RUBRO_NEGRA *arvore, NO *no, bool vermelho) {
  if (no != NULL && no->vermelho != vermelho) {
    no->vermelho = vermelho;
    arvore->alteracoes_cor++;
  }
}

static void ajustar_cores(RUBRO_NEGRA *dados, NO *no) {
  while (no != NULL) {
    if (no_vermelho(no->direita) && !no_vermelho(no->esquerda)) {
      NO *topo = rotacionar_esquerda(dados, no);
      definir_cor(dados, topo, no->vermelho);
      definir_cor(dados, no, true);
      no = topo;
    }
    if (no_vermelho(no->esquerda) && no_vermelho(no->esquerda->esquerda)) {
      NO *topo = rotacionar_direita(dados, no);
      definir_cor(dados, topo, no->vermelho);
      definir_cor(dados, no, true);
      no = topo;
    }
    if (no_vermelho(no->esquerda) && no_vermelho(no->direita)) {
      definir_cor(dados, no, !no->vermelho);
      definir_cor(dados, no->esquerda, false);
      definir_cor(dados, no->direita, false);
    }
    no = no->pai;
  }
  definir_cor(dados, dados->raiz, false);
}
bool rubro_negra_inserir(RUBRO_NEGRA *arvore, const char *chave, off_t offset) {
  NO *novo;
  if (arvore == NULL || !inserir_no(arvore, chave, offset, &novo)) {
    return false;
  }
  if (novo != NULL) {
    ajustar_cores(arvore, novo);
  }
  return true;
}

POSICOES *rubro_negra_buscar(RUBRO_NEGRA *arvore, const char *chave) {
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

void rubro_negra_apagar(RUBRO_NEGRA *arvore) {
  if (arvore != NULL) {
    apagar_no(arvore->raiz);
    free(arvore);
  }
}

/* Percorre a subárvore pelos vínculos de pai, sem guardar altura nos nós. */
static int altura_subarvore(const NO *raiz) {
  if (raiz == NULL) {
    return 0;
  }
  const NO *no = raiz;
  const NO *anterior = raiz->pai;
  int nivel = 1, altura = 1;
  while (no != raiz->pai) {
    const NO *seguinte;
    if (anterior == no->pai && no->esquerda != NULL) {
      seguinte = no->esquerda;
    } else if (anterior != no->direita && no->direita != NULL) {
      seguinte = no->direita;
    } else {
      seguinte = no->pai;
    }
    nivel += seguinte == no->pai ? -1 : 1;
    if (nivel > altura) {
      altura = nivel;
    }
    anterior = no;
    no = seguinte;
  }
  return altura;
}

int rubro_negra_altura(const RUBRO_NEGRA *arvore) {
  return arvore == NULL ? 0 : altura_subarvore(arvore->raiz);
}

long rubro_negra_distintas(const RUBRO_NEGRA *arvore) {
  return arvore == NULL ? 0 : arvore->chaves_distintas;
}

long rubro_negra_comparacoes(const RUBRO_NEGRA *arvore) {
  return arvore == NULL ? 0 : arvore->comparacoes;
}

long rubro_negra_rotacoes(const RUBRO_NEGRA *arvore) {
  return arvore == NULL ? 0 : arvore->rotacoes;
}

long rubro_negra_recores(const RUBRO_NEGRA *arvore) {
  return arvore == NULL ? 0 : arvore->alteracoes_cor;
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
bool rubro_negra_salvar(const RUBRO_NEGRA *arvore, FILE *arquivo) {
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
      unsigned char vermelho = no->vermelho;
      int altura = altura_subarvore(no);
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
  no->vermelho = vermelho != 0;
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
bool rubro_negra_carregar(RUBRO_NEGRA *arvore, FILE *arquivo) {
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
