#ifndef EXPORTACAO_H
#define EXPORTACAO_H

#include <stdbool.h>
#include <stdio.h>

bool exportacao_escrever(FILE *dados, FILE *saida, const long *offsets,
                        unsigned long quantidade, double *leitura, double *escrita);

#endif
