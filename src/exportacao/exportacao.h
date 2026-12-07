#ifndef EXPORTACAO_H
#define EXPORTACAO_H

#include <sys/types.h>
#include <stdbool.h>
#include <stdio.h>

bool exportacao_escrever(FILE *dados, FILE *saida, const off_t *offsets,
                        unsigned long quantidade, double *leitura, double *escrita);

#endif
