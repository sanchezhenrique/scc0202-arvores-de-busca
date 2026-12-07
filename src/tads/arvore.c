#include "arvore.h"
#include "interno/estrutura.h"

#include <stdlib.h>
#include "../texto.h"
#include "abb.h"
#include "avl.h"
#include "rubro_negra.h"

typedef struct {
  bool (*inserir)(ARVORE *, const char *, off_t);
  NO *(*buscar)(DADOS_ARVORE *, const char *);
  void (*apagar)(NO *);
  bool (*salvar)(FILE *, const ARVORE *);
  bool (*carregar)(FILE *, ARVORE *);
} OPERACOES;

static void apagar_no(NO *no);
static bool salvar_nos(FILE *arquivo, const ARVORE *arvore);
static bool carregar_nos(FILE *arquivo, ARVORE *arvore);

struct arvore_ {
  const char *tipo;
  OPERACOES operacoes;
  union {
    ABB abb;
    AVL avl;
    RUBRO_NEGRA rubro_negra;
  } estrutura;
  DADOS_ARVORE *dados;
};

int altura_balanceada(const NO *no) {
  return no == NULL ? 0 : ((const NO_AVL *)no)->altura;
}

void atualizar_altura(NO *no) {
  int altura_esquerda;
  int altura_direita;

  if (no == NULL) {
    return;
  }
  altura_esquerda = altura_balanceada(no->esquerda);
  altura_direita = altura_balanceada(no->direita);
  ((NO_AVL *)no)->altura = (altura_esquerda > altura_direita ? altura_esquerda :
                altura_direita) + 1;
}

static NO *alocar_no(TIPO_ARVORE tipo) {
  switch (tipo) {
    case TIPO_ABB: return calloc(1, sizeof(NO));
    case TIPO_AVL: return calloc(1, sizeof(NO_AVL));
    case TIPO_RN:  return calloc(1, sizeof(NO_RN));
  }
  return NULL;
}

NO *no_criar(const char *chave, off_t offset, TIPO_ARVORE tipo) {
  NO *no = alocar_no(tipo);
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
  no->quantidade = 1;
  no->consultado = false;
  no->posicoes = posicao;
  no->fim = posicao;
  no->esquerda = NULL;
  no->direita = NULL;
  no->pai = NULL;
  if (tipo != TIPO_ABB) {
    ((NO_AVL *)no)->altura = 1;
  }
  if (tipo == TIPO_RN) {
    ((NO_RN *)no)->vermelho = true;
  }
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

static bool inserir_rubro_negra(ARVORE *arvore, const char *chave, off_t offset) {
  return rubro_negra_inserir(&arvore->estrutura.rubro_negra, chave, offset);
}

static bool inserir_avl(ARVORE *arvore, const char *chave, off_t offset) {
  return avl_inserir(&arvore->estrutura.avl, chave, offset);
}

static bool inserir_abb(ARVORE *arvore, const char *chave, off_t offset) {
  return abb_inserir(&arvore->estrutura.abb, chave, offset);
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
    arvore->operacoes = (OPERACOES){inserir_abb, buscar_no, apagar_no, salvar_nos, carregar_nos};
    arvore->dados = &arvore->estrutura.abb.dados;
    arvore->dados->tipo = TIPO_ABB;
  } else if (texto_comparar(tipo, "avl") == 0) {
    arvore->tipo = "avl";
    arvore->operacoes = (OPERACOES){inserir_avl, buscar_no, apagar_no, salvar_nos, carregar_nos};
    arvore->dados = &arvore->estrutura.avl.dados;
    arvore->dados->tipo = TIPO_AVL;
  } else if (texto_comparar(tipo, "rubro_negra") == 0) {
    arvore->tipo = "rubro_negra";
    arvore->operacoes = (OPERACOES){inserir_rubro_negra, buscar_no, apagar_no, salvar_nos, carregar_nos};
    arvore->dados = &arvore->estrutura.rubro_negra.dados;
    arvore->dados->tipo = TIPO_RN;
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
    (*arvore)->operacoes.apagar((*arvore)->dados->raiz);
    free(*arvore);
    *arvore = NULL;
  }
}

bool anexar_offset(NO *no, off_t offset) {
  POSICAO *posicao = malloc(sizeof(*posicao));
  if (posicao == NULL) {
    return false;
  }
  posicao->offset = offset;
  posicao->proxima = NULL;
  no->fim->proxima = posicao;
  no->fim = posicao;
  no->quantidade++;
  return true;
}

bool inserir_no(DADOS_ARVORE *arvore, const char *chave, off_t offset, NO **inserido) {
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
      return anexar_offset(atual, offset);
    }
    atual = comparacao < 0 ? atual->esquerda : atual->direita;
  }
  novo = no_criar(chave, offset, arvore->tipo);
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

bool arvore_inserir(ARVORE *arvore, const char *chave, off_t offset) {
  if (arvore == NULL) {
    return false;
  }
  return arvore->operacoes.inserir(arvore, chave, offset);
}

NO *arvore_buscar(ARVORE *arvore, const char *chave) {
  return arvore == NULL ? NULL : arvore->operacoes.buscar(arvore->dados, chave);
}

long no_quantidade(const NO *no) {
  return no == NULL ? 0 : no->quantidade;
}

POSICAO *no_consultar_posicoes(NO *no) {
  if (no == NULL || no->consultado) {
    return NULL;
  }
  no->consultado = true;
  return no->posicoes;
}

off_t posicao_offset(const POSICAO *posicao) {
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
  if (arvore == NULL) {
    return 0;
  }
  return arvore->dados->tipo == TIPO_ABB ? arvore->estrutura.abb.altura :
         altura_balanceada(arvore->dados->raiz);
}

long arvore_distintas(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->dados->chaves_distintas;
}

const char *arvore_tipo(const ARVORE *arvore) {
  return arvore == NULL ? NULL : arvore->tipo;
}

bool arvore_salvar(FILE *arquivo, const ARVORE *arvore) {
  return arvore != NULL && arvore->operacoes.salvar(arquivo, arvore);
}

bool arvore_carregar(FILE *arquivo, ARVORE *arvore) {
  return arvore != NULL && arvore->operacoes.carregar(arquivo, arvore);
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
static bool salvar_nos(FILE *arquivo, const ARVORE *arvore) {
  const NO *raiz = arvore->dados->raiz;
  const NO **pilha = NULL;
  unsigned long quantidade = 0;
  unsigned long capacidade = 0;
  bool sucesso;

  if (arquivo == NULL) {
    return false;
  }
  if (arvore->dados->tipo == TIPO_ABB &&
      fwrite(&arvore->estrutura.abb.altura, sizeof(int), 1, arquivo) != 1) {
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
      unsigned char vermelho = arvore->dados->tipo == TIPO_RN &&
                               ((const NO_RN *)no)->vermelho;
      int altura = arvore->dados->tipo == TIPO_ABB ? 0 : altura_balanceada(no);
      unsigned long tamanho = (unsigned long)texto_tamanho(no->chave);
      POSICAO *posicao;
      sucesso = fwrite(&tamanho, sizeof(tamanho), 1, arquivo) == 1 &&
                fwrite(no->chave, 1, tamanho, arquivo) == tamanho &&
                fwrite(&altura, sizeof(altura), 1, arquivo) == 1 &&
                fwrite(&vermelho, 1, 1, arquivo) == 1 &&
                fwrite(&no->quantidade, sizeof(no->quantidade),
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

static NO *ler_registro_no(FILE *arquivo, NO *pai, TIPO_ARVORE tipo, bool *sucesso) {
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
  no = alocar_no(tipo);
  if (no == NULL) {
    free(chave);
    *sucesso = false;
    return NULL;
  }
  no->chave = chave;
  no->quantidade = quantidade;
  if (tipo != TIPO_ABB) {
    ((NO_AVL *)no)->altura = altura;
  }
  if (tipo == TIPO_RN) {
    ((NO_RN *)no)->vermelho = vermelho != 0;
  }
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
static bool carregar_nos(FILE *arquivo, ARVORE *arvore) {
  FILHO_PENDENTE *pilha = NULL;
  unsigned long quantidade = 0;
  unsigned long capacidade = 0;
  bool sucesso = true;
  NO *raiz;

  if (arquivo == NULL || arvore == NULL) {
    return false;
  }
  if (arvore->dados->tipo == TIPO_ABB &&
      fread(&arvore->estrutura.abb.altura, sizeof(int), 1, arquivo) != 1) {
    return false;
  }
  raiz = ler_registro_no(arquivo, NULL, arvore->dados->tipo, &sucesso);
  if (sucesso && raiz != NULL) {
    sucesso = empilhar_filho(&pilha, &quantidade, &capacidade,
                             &raiz->direita, raiz) &&
              empilhar_filho(&pilha, &quantidade, &capacidade,
                             &raiz->esquerda, raiz);
  }
  long distintas = raiz != NULL;
  while (sucesso && quantidade > 0) {
    FILHO_PENDENTE filho = pilha[--quantidade];
    NO *no = ler_registro_no(arquivo, filho.pai, arvore->dados->tipo, &sucesso);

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
