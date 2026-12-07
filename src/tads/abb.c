#include "abb.h"
#include "../texto.h"
#include <stdlib.h>

typedef struct no_abb {
  char *chave;
  POSICOES posicoes;
  struct no_abb *esquerda, *direita, *pai;
} NO;

struct abb_ {
  NO *raiz;
  long chaves_distintas;
  long comparacoes;
  int altura;
};

ABB *abb_criar(void) {
  return calloc(1, sizeof(ABB));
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
  return no;
}

bool abb_inserir(ABB *arvore, const char *chave, off_t offset) {
  if (arvore == NULL || chave == NULL || offset < 0) {
    return false;
  }
  NO **ramo = &arvore->raiz;
  NO *pai = NULL;
  int nivel = 1;
  while (*ramo != NULL) {
    pai = *ramo;
    int ordem = texto_comparar(chave, pai->chave);
    arvore->comparacoes++;
    if (ordem == 0) {
      return posicoes_anexar(&pai->posicoes, offset);
    }
    ramo = ordem < 0 ? &pai->esquerda : &pai->direita;
    nivel++;
  }
  *ramo = no_criar(chave, offset);
  if (*ramo == NULL) {
    return false;
  }
  (*ramo)->pai = pai;
  arvore->chaves_distintas++;
  if (nivel > arvore->altura) {
    arvore->altura = nivel;
  }
  return true;
}

POSICOES *abb_buscar(ABB *arvore, const char *chave) {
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

void abb_apagar(ABB *arvore) {
  if (arvore != NULL) {
    apagar_no(arvore->raiz);
    free(arvore);
  }
}

int abb_altura(const ABB *arvore) {
  return arvore == NULL ? 0 : arvore->altura;
}

long abb_distintas(const ABB *arvore) {
  return arvore == NULL ? 0 : arvore->chaves_distintas;
}

long abb_comparacoes(const ABB *arvore) {
  return arvore == NULL ? 0 : arvore->comparacoes;
}

long abb_rotacoes(const ABB *arvore) {
  (void)arvore;
  return 0;
}

long abb_recores(const ABB *arvore) {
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
bool abb_salvar(const ABB *arvore, FILE *arquivo) {
  const NO *raiz = arvore == NULL ? NULL : arvore->raiz;
  const NO **pilha = NULL;
  unsigned long quantidade = 0;
  unsigned long capacidade = 0;
  bool sucesso;

  if (arquivo == NULL || arvore == NULL) {
    return false;
  }
  if (fwrite(&arvore->altura, sizeof(int), 1, arquivo) != 1) {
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
      int altura = 0;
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
bool abb_carregar(ABB *arvore, FILE *arquivo) {
  FILHO_PENDENTE *pilha = NULL;
  unsigned long quantidade = 0;
  unsigned long capacidade = 0;
  bool sucesso = true;
  NO *raiz;

  if (arquivo == NULL || arvore == NULL) {
    return false;
  }
  if (fread(&arvore->altura, sizeof(int), 1, arquivo) != 1) {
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
