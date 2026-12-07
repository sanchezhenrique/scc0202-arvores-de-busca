/* Operações usadas no projeto para comparar e copiar chaves sem string.h. */
#include "texto.h"

int texto_comparar(const char *a, const char *b) {
  while (*a != '\0' && *a == *b) {
    a++;
    b++;
  }
  return (unsigned char)*a - (unsigned char)*b;
}

size_t texto_tamanho(const char *texto) {
  size_t tamanho = 0;
  while (texto[tamanho] != '\0') {
    tamanho++;
  }
  return tamanho;
}

void texto_copiar(char *destino, const char *origem) {
  while (*origem != '\0') {
    *destino++ = *origem++;
  }
  *destino = '\0';
}
