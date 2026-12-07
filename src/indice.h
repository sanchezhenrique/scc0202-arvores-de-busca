#ifndef INDICE_H
#define INDICE_H

#include "tads/arvore.h"

typedef struct indice_ INDICE;

bool indice_construir(const char *leitor, const char *entrada,
                      const char *tipo_arvore, const char *coluna,
                      const char *arquivo_indice, long limite);
bool resumo_arquivo(FILE *arquivo, unsigned long long *resumo);
INDICE *indice_carregar(const char *arquivo_indice,
                     const char *leitor, unsigned long long resumo);
const char *indice_coluna(const INDICE *indice);
ARVORE *indice_arvore(const INDICE *indice);
void indice_liberar(INDICE **indice);

#endif
