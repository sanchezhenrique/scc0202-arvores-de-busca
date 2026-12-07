#ifndef CSV_H
#define CSV_H

#include <stdbool.h>
#include <stdio.h>

char *csv_ler_linha(FILE *arquivo);
char *csv_campo(char **proximo, char delimitador);
#endif
