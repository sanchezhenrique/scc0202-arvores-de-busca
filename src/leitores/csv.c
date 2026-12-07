#include "csv.h"

#include <stdlib.h>

/* Uma linha física corresponde a um registro, inclusive a última sem quebra. */
char *csv_ler_linha(FILE *arquivo) {
  size_t capacidade = 256;
  size_t tamanho = 0;
  int c = fgetc(arquivo);
  char *linha;

  if (c == EOF) {
    return NULL;
  }
  linha = malloc(capacidade);
  while (linha != NULL) {
    linha[tamanho++] = (char)c;
    if (tamanho == capacidade) {
      capacidade *= 2;
      char *nova = realloc(linha, capacidade);
      if (nova == NULL) {
        free(linha);
        return NULL;
      }
      linha = nova;
    }
    if (c == '\n') {
      break;
    }
    c = fgetc(arquivo);
    if (c == EOF) {
      break;
    }
  }
  if (linha != NULL) {
    linha[tamanho] = '\0';
  }
  return linha;
}

/* Decodifica o próximo campo no próprio espaço ocupado no registro. */
char *csv_campo(char **proximo, char delimitador) {
  char *inicio = *proximo;
  char *leitura = inicio;
  char *escrita = inicio;
  bool aspas = false;

  if (inicio == NULL) {
    return NULL;
  }
  while (*leitura != '\0' && *leitura != '\r' && *leitura != '\n') {
    if (*leitura == '"') {
      leitura++;
      if (aspas && *leitura == '"') {
        *escrita++ = *leitura++;
      } else {
        aspas = !aspas;
      }
    } else if (!aspas && *leitura == delimitador) {
      break;
    } else {
      *escrita++ = *leitura++;
    }
  }
  *proximo = *leitura == delimitador ? leitura + 1 : NULL;
  *escrita = '\0';
  return aspas ? NULL : inicio;
}
