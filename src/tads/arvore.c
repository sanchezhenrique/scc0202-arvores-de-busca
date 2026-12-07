#include "arvore.h"
#include "interno/estrutura.h"

#include <stdlib.h>
#include "../texto.h"
#include "abb.h"
#include "avl.h"
#include "rubro_negra.h"

struct arvore_ {
  const char *tipo;
  union {
    ABB abb;
    AVL avl;
    RUBRO_NEGRA rubro_negra;
  } estrutura;
  DADOS_ARVORE *dados;
};

static int altura_no(const NO *no) {
  return no == NULL ? 0 : no->altura;
}

void atualizar_altura(NO *no) {
  int altura_esquerda;
  int altura_direita;

  if (no == NULL) {
    return;
  }
  altura_esquerda = altura_no(no->esquerda);
  altura_direita = altura_no(no->direita);
  no->altura = (altura_esquerda > altura_direita ? altura_esquerda :
                altura_direita) + 1;
}

static NO *no_criar(const char *chave, long offset) {
  NO *no = malloc(sizeof(*no));
  POSICAO *posicao = malloc(sizeof(*posicao));
  unsigned long tamanho = (unsigned long)texto_tamanho(chave) + 1;

  if (no == NULL || posicao == NULL) {
    free(no);
    free(posicao);
    return NULL;
  }
  no->chave = malloc(tamanho);
  if (no->chave == NULL) {
    free(no);
    free(posicao);
    return NULL;
  }
  texto_copiar(no->chave, chave);
  posicao->offset = offset;
  posicao->proxima = NULL;
  no->consultado = false;
  no->posicoes = posicao;
  no->fim = posicao;
  no->esquerda = NULL;
  no->direita = NULL;
  no->pai = NULL;
  no->altura = 1;
  no->vermelho = true;
  return no;
}

NO *rotacionar_esquerda(DADOS_ARVORE *arvore, NO *no) {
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

NO *rotacionar_direita(DADOS_ARVORE *arvore, NO *no) {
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

ARVORE *arvore_criar(const char *tipo) {
  ARVORE *arvore;

  if (tipo == NULL) {
    return NULL;
  }
  arvore = calloc(1, sizeof(*arvore));
  if (arvore == NULL) {
    return NULL;
  }
  if (texto_comparar(tipo, "abb") == 0) {
    arvore->tipo = "abb";
    arvore->dados = &arvore->estrutura.abb.dados;
  } else if (texto_comparar(tipo, "avl") == 0) {
    arvore->tipo = "avl";
    arvore->dados = &arvore->estrutura.avl.dados;
  } else if (texto_comparar(tipo, "rubro_negra") == 0) {
    arvore->tipo = "rubro_negra";
    arvore->dados = &arvore->estrutura.rubro_negra.dados;
  } else {
    free(arvore);
    return NULL;
  }
  return arvore;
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
      {
        POSICAO *posicao = no->posicoes;

        while (posicao != NULL) {
          POSICAO *seguinte = posicao->proxima;

          free(posicao);
          posicao = seguinte;
        }
      }
      free(no->chave);
      free(no);
      no = pai;
    }
  }
}

void arvore_apagar(ARVORE **arvore) {
  if (arvore != NULL && *arvore != NULL) {
    apagar_no((*arvore)->dados->raiz);
    free(*arvore);
    *arvore = NULL;
  }
}

bool inserir_no(DADOS_ARVORE *arvore, const char *chave, long offset, NO **inserido) {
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
    POSICAO *posicao;

    pai = atual;
    comparacao = texto_comparar(chave, atual->chave);
    arvore->comparacoes++;
    if (comparacao == 0) {
      /* Uma chave repetida compartilha o nó e acrescenta somente o offset. */
      posicao = malloc(sizeof(*posicao));
      if (posicao == NULL) {
        return false;
      }
      posicao->offset = offset;
      posicao->proxima = NULL;
      atual->fim->proxima = posicao;
      atual->fim = posicao;
      return true;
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

NO *buscar_no(DADOS_ARVORE *arvore, const char *chave) {
  NO *atual;

  if (arvore == NULL || chave == NULL) {
    return NULL;
  }
  atual = arvore->raiz;
  while (atual != NULL) {
    int comparacao = texto_comparar(chave, atual->chave);

    arvore->comparacoes++;
    if (comparacao == 0) {
      return atual;
    }
    atual = comparacao < 0 ? atual->esquerda : atual->direita;
  }
  return NULL;
}

bool arvore_inserir(ARVORE *arvore, const char *chave, long offset) {
  if (arvore == NULL) {
    return false;
  }
  if (texto_comparar(arvore->tipo, "abb") == 0) {
    return abb_inserir(&arvore->estrutura.abb, chave, offset);
  }
  if (texto_comparar(arvore->tipo, "avl") == 0) {
    return avl_inserir(&arvore->estrutura.avl, chave, offset);
  }
  return rubro_negra_inserir(&arvore->estrutura.rubro_negra, chave, offset);
}

NO *arvore_buscar(ARVORE *arvore, const char *chave) {
  return arvore == NULL ? NULL : buscar_no(arvore->dados, chave);
}

POSICAO *no_consultar_posicoes(NO *no) {
  if (no == NULL || no->consultado) {
    return NULL;
  }
  no->consultado = true;
  return no->posicoes;
}

long posicao_offset(const POSICAO *posicao) {
  return posicao == NULL ? -1 : posicao->offset;
}

POSICAO *posicao_proxima(const POSICAO *posicao) {
  return posicao == NULL ? NULL : posicao->proxima;
}

long arvore_comparacoes(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->dados->comparacoes;
}

long arvore_rotacoes(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->dados->rotacoes;
}

long arvore_recores(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->dados->alteracoes_cor;
}

int arvore_altura(const ARVORE *arvore) {
  return arvore == NULL ? 0 : altura_no(arvore->dados->raiz);
}

long arvore_distintas(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->dados->chaves_distintas;
}

const char *arvore_tipo(const ARVORE *arvore) {
  return arvore == NULL ? NULL : arvore->tipo;
}

NO *arvore_raiz(const ARVORE *arvore) {
  return arvore == NULL ? NULL : arvore->dados->raiz;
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
bool arvore_salvar_no(FILE *arquivo, const NO *raiz) {
  const NO **pilha = NULL;
  unsigned long quantidade = 0;
  unsigned long capacidade = 0;
  bool sucesso;

  if (arquivo == NULL) {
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
      unsigned char vermelho = no->vermelho ? 1 : 0;
      unsigned long tamanho = (unsigned long)texto_tamanho(no->chave);
      long quantidade_posicoes = 0;
      POSICAO *posicao;

      for (posicao = no->posicoes; posicao != NULL;
           posicao = posicao->proxima) {
        quantidade_posicoes++;
      }
      sucesso = fwrite(&tamanho, sizeof(tamanho), 1, arquivo) == 1 &&
                fwrite(no->chave, 1, tamanho, arquivo) == tamanho &&
                fwrite(&no->altura, sizeof(no->altura), 1, arquivo) == 1 &&
                fwrite(&vermelho, 1, 1, arquivo) == 1 &&
                fwrite(&quantidade_posicoes, sizeof(quantidade_posicoes),
                       1, arquivo) == 1;
      for (posicao = no->posicoes; sucesso && posicao != NULL;
           posicao = posicao->proxima) {
        sucesso = fwrite(&posicao->offset, sizeof(posicao->offset),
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
  no->vermelho = vermelho != 0;
  for (i = 0; i < quantidade; i++) {
    POSICAO *posicao = malloc(sizeof(*posicao));

    if (posicao == NULL ||
        fread(&posicao->offset, sizeof(posicao->offset), 1, arquivo) != 1) {
      free(posicao);
      *sucesso = false;
      apagar_no(no);
      return NULL;
    }
    posicao->proxima = NULL;
    if (no->fim == NULL) {
      no->posicoes = posicao;
    } else {
      no->fim->proxima = posicao;
    }
    no->fim = posicao;
  }
  no->pai = pai;
  return no;
}

/* Reconstrói os filhos na ordem pré-fixada pelo arquivo, sem recursão. */
bool arvore_carregar(FILE *arquivo, ARVORE *arvore) {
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
  arvore->dados->raiz = raiz;
  arvore->dados->chaves_distintas = distintas;
  return true;
}
