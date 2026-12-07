#include "exportacao.h"

#include "../leitores/csv.h"
#include "../tempo.h"

bool exportacao_escrever(FILE *dados, FILE *saida, const off_t *offsets,
                        unsigned long quantidade, double *leitura, double *escrita) {
  /* O cabeçalho está na posição inicial. Depois vêm os offsets em ordem. */
  for (unsigned long i = 0; i <= quantidade; i++) {
    double inicio = tempo_ms();
    if (i > 0 && fseeko(dados, offsets[i - 1], SEEK_SET) != 0) {
      return false;
    }
    char *linha = csv_ler_linha(dados);
    *leitura += tempo_ms() - inicio;
    if (linha == NULL || ferror(dados)) {
      free(linha);
      return false;
    }
    inicio = tempo_ms();
    bool sucesso = fputs(linha, saida) != EOF;
    *escrita += tempo_ms() - inicio;
    free(linha);
    if (!sucesso) {
      return false;
    }
  }
  return true;
}
