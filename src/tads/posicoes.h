#ifndef POSICOES_H
#define POSICOES_H

#include <stdbool.h>
#include <sys/types.h>

typedef struct posicao_ POSICAO;
typedef struct {
  POSICAO *inicio;
  POSICAO *fim;
  long quantidade;
  bool consultada;
} POSICOES;

bool posicoes_anexar(POSICOES *lista, off_t offset);
long posicoes_contar(const POSICOES *lista);
POSICAO *posicoes_consultar(POSICOES *lista);
off_t posicao_offset(const POSICAO *posicao);
POSICAO *posicao_proxima(const POSICAO *posicao);
void posicoes_liberar(POSICOES *lista);

#endif
