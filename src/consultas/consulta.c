#include "consulta.h"
#include <stdlib.h>

bool consulta_separar(char *linha, char **coluna, char **chave) {
  if (linha == NULL || coluna == NULL || chave == NULL ||
      linha[0] != 'K' || linha[1] != 'E' || linha[2] != 'Y' || linha[3] != '|') {
    return false;
  }
  *coluna = linha + 4;
  linha = *coluna;
  while (*linha != '|' && *linha != '\0') {
    linha++;
  }
  if (*linha != '|' || linha == *coluna) {
    return false;
  }
  *linha++ = '\0';
  *chave = linha;
  while (*linha != '\r' && *linha != '\n' && *linha != '\0') {
    linha++;
  }
  *linha = '\0';
  return true;
}
