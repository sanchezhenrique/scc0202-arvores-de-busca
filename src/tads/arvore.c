#include "arvore.h"
#include "abb.h"
#include "avl.h"
#include "rubro_negra.h"
#include "../texto.h"
#include <stdlib.h>

typedef struct {
  const char *tipo;
  void *(*criar)(void);
  void (*apagar)(void *a);
  bool (*inserir)(void *a, const char *chave, off_t offset);
  POSICOES * (*buscar)(void *a, const char *chave);
  int (*altura)(const void *a);
  long (*distintas)(const void *a);
  long (*comparacoes)(const void *a);
  long (*rotacoes)(const void *a);
  long (*recores)(const void *a);
  bool (*salvar)(const void *a, FILE *arquivo);
  bool (*carregar)(void *a, FILE *arquivo);
} OPERACOES;

struct arvore_ {
  const OPERACOES *op;
  void *tad;
};

static void *criar_abb(void) { return abb_criar(); }
static void apagar_abb(void *a) { abb_apagar(a); }
static bool inserir_abb(void *a, const char *chave, off_t offset) { return abb_inserir(a, chave, offset); }
static POSICOES *buscar_abb(void *a, const char *chave) { return abb_buscar(a, chave); }
static int altura_abb(const void *a) { return abb_altura(a); }
static long distintas_abb(const void *a) { return abb_distintas(a); }
static long comparacoes_abb(const void *a) { return abb_comparacoes(a); }
static long rotacoes_abb(const void *a) { return abb_rotacoes(a); }
static long recores_abb(const void *a) { return abb_recores(a); }
static bool salvar_abb(const void *a, FILE *arquivo) { return abb_salvar(a, arquivo); }
static bool carregar_abb(void *a, FILE *arquivo) { return abb_carregar(a, arquivo); }
static void *criar_avl(void) { return avl_criar(); }
static void apagar_avl(void *a) { avl_apagar(a); }
static bool inserir_avl(void *a, const char *chave, off_t offset) { return avl_inserir(a, chave, offset); }
static POSICOES *buscar_avl(void *a, const char *chave) { return avl_buscar(a, chave); }
static int altura_avl(const void *a) { return avl_altura(a); }
static long distintas_avl(const void *a) { return avl_distintas(a); }
static long comparacoes_avl(const void *a) { return avl_comparacoes(a); }
static long rotacoes_avl(const void *a) { return avl_rotacoes(a); }
static long recores_avl(const void *a) { return avl_recores(a); }
static bool salvar_avl(const void *a, FILE *arquivo) { return avl_salvar(a, arquivo); }
static bool carregar_avl(void *a, FILE *arquivo) { return avl_carregar(a, arquivo); }
static void *criar_rubro_negra(void) { return rubro_negra_criar(); }
static void apagar_rubro_negra(void *a) { rubro_negra_apagar(a); }
static bool inserir_rubro_negra(void *a, const char *chave, off_t offset) { return rubro_negra_inserir(a, chave, offset); }
static POSICOES *buscar_rubro_negra(void *a, const char *chave) { return rubro_negra_buscar(a, chave); }
static int altura_rubro_negra(const void *a) { return rubro_negra_altura(a); }
static long distintas_rubro_negra(const void *a) { return rubro_negra_distintas(a); }
static long comparacoes_rubro_negra(const void *a) { return rubro_negra_comparacoes(a); }
static long rotacoes_rubro_negra(const void *a) { return rubro_negra_rotacoes(a); }
static long recores_rubro_negra(const void *a) { return rubro_negra_recores(a); }
static bool salvar_rubro_negra(const void *a, FILE *arquivo) { return rubro_negra_salvar(a, arquivo); }
static bool carregar_rubro_negra(void *a, FILE *arquivo) { return rubro_negra_carregar(a, arquivo); }

ARVORE *arvore_criar(const char *tipo) {
  static const OPERACOES tabelas[] = {
  {"abb", criar_abb, apagar_abb, inserir_abb, buscar_abb, altura_abb, distintas_abb, comparacoes_abb, rotacoes_abb, recores_abb, salvar_abb, carregar_abb},
  {"avl", criar_avl, apagar_avl, inserir_avl, buscar_avl, altura_avl, distintas_avl, comparacoes_avl, rotacoes_avl, recores_avl, salvar_avl, carregar_avl},
  {"rubro_negra", criar_rubro_negra, apagar_rubro_negra, inserir_rubro_negra, buscar_rubro_negra, altura_rubro_negra, distintas_rubro_negra, comparacoes_rubro_negra, rotacoes_rubro_negra, recores_rubro_negra, salvar_rubro_negra, carregar_rubro_negra}
  };
  for (size_t i = 0; tipo != NULL && i < sizeof(tabelas)/sizeof(tabelas[0]); i++) {
    if (texto_comparar(tipo, tabelas[i].tipo) == 0) {
      ARVORE *arvore = malloc(sizeof(*arvore));
      if (arvore != NULL) {
        arvore->op = &tabelas[i];
        arvore->tad = arvore->op->criar();
        if (arvore->tad == NULL) {
          free(arvore);
          return NULL;
        }
      }
      return arvore;
    }
  }
  return NULL;
}

void arvore_apagar(ARVORE **arvore) {
  if (arvore != NULL && *arvore != NULL) {
    (*arvore)->op->apagar((*arvore)->tad);
    free(*arvore);
    *arvore = NULL;
  }
}

const char *arvore_tipo(const ARVORE *arvore) {
  return arvore == NULL ? NULL : arvore->op->tipo;
}

bool arvore_inserir(ARVORE *arvore, const char *chave, off_t offset) {
  return arvore == NULL ? false : arvore->op->inserir(arvore->tad, chave, offset);
}

POSICOES *arvore_buscar(ARVORE *arvore, const char *chave) {
  return arvore == NULL ? NULL : arvore->op->buscar(arvore->tad, chave);
}

int arvore_altura(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->op->altura(arvore->tad);
}

long arvore_distintas(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->op->distintas(arvore->tad);
}

long arvore_comparacoes(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->op->comparacoes(arvore->tad);
}

long arvore_rotacoes(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->op->rotacoes(arvore->tad);
}

long arvore_recores(const ARVORE *arvore) {
  return arvore == NULL ? 0 : arvore->op->recores(arvore->tad);
}

bool arvore_salvar(FILE *arquivo, const ARVORE *arvore) {
  return arvore == NULL ? false : arvore->op->salvar(arvore->tad, arquivo);
}

bool arvore_carregar(FILE *arquivo, ARVORE *arvore) {
  return arvore == NULL ? false : arvore->op->carregar(arvore->tad, arquivo);
}
