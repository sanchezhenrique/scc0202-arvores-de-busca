#ifndef INDICE_H
#define INDICE_H

#include "tads/arvore.h"
#include <time.h>

typedef struct indice_ INDICE;

bool indice_construir(const char *leitor, const char *entrada,
                      const char *tipo_arvore, const char *coluna,
                      const char *arquivo_indice, long limite);
typedef struct {
  off_t tamanho;
  struct timespec modificacao;
  unsigned long long hash;
} MARCA_CSV;

bool marca_csv(FILE *arquivo, MARCA_CSV *marca);
INDICE *indice_carregar(const char *arquivo_indice,
                     const char *leitor, const MARCA_CSV *marca);
const char *indice_coluna(const INDICE *indice);
ARVORE *indice_arvore(const INDICE *indice);
void indice_liberar(INDICE **indice);

#endif
