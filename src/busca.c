#include "busca.h"

#include "indice.h"
#include "consultas/consulta.h"
#include "exportacao/exportacao.h"
#include "leitores/csv.h"

#include <stdio.h>
#include <stdlib.h>
#include "texto.h"
#include "tempo.h"

static int comparar_offsets(const void *primeiro, const void *segundo) {
  off_t a = *(const off_t *)primeiro;
  off_t b = *(const off_t *)segundo;

  if (a < b) {
    return -1;
  }
  return a > b;
}

static bool adicionar_offsets(POSICAO *posicao, off_t **offsets,
                              unsigned long *quantidade,
                              unsigned long *capacidade) {
  while (posicao != NULL) {
    if (*quantidade == *capacidade) {
      unsigned long nova_capacidade = *capacidade == 0 ? 128 : *capacidade * 2;
      off_t *novo_vetor = realloc(*offsets,
                                 nova_capacidade * sizeof(*novo_vetor));

      if (novo_vetor == NULL) {
        return false;
      }
      *offsets = novo_vetor;
      *capacidade = nova_capacidade;
    }
    (*offsets)[(*quantidade)++] = posicao_offset(posicao);
    posicao = posicao_proxima(posicao);
  }
  return true;
}

static bool executar_consultas(FILE *arquivo, INDICE **indices, int quantidade,
                               off_t **offsets, unsigned long *total,
                               unsigned long *capacidade,
                               unsigned long long *encontrados, long *consultas, long *comparacoes, double *tempo_busca) {
  char *linha;

  while ((linha = csv_ler_linha(arquivo)) != NULL) {
    char *coluna;
    char *chave;
    bool encontrou_indice = false;
    int i;

    const char *inicio = linha;
    while (*inicio == ' ' || *inicio == '\t' || *inicio == '\r' || *inicio == '\n') {
      inicio++;
    }
    if (*inicio == '\0') {
      free(linha);
      continue;
    }
    if (!consulta_separar(linha, &coluna, &chave)) {
      free(linha);
      return false;
    }
    (*consultas)++;
    for (i = 0; i < quantidade; i++) {
      if (texto_comparar(coluna, indice_coluna(indices[i])) == 0) {
        ARVORE *arvore = indice_arvore(indices[i]);
        long anteriores = arvore_comparacoes(arvore);
        double inicio = tempo_ms();
        POSICOES *lista = arvore_buscar(arvore, chave);

        *tempo_busca += tempo_ms() - inicio;
        *encontrados += posicoes_contar(lista);
        encontrou_indice = true;
        *comparacoes += arvore_comparacoes(arvore) - anteriores;
        if (!adicionar_offsets(posicoes_consultar(lista), offsets, total, capacidade)) {
          free(linha);
          return false;
        }
        break;
      }
    }
    free(linha);
    if (!encontrou_indice) {
      return false;
    }
  }
  return feof(arquivo) && !ferror(arquivo);
}

bool busca_executar(const char *leitor, const char *entrada,
                    char *const arquivos_indice[], int quantidade_indices,
                    const char *arquivo_consulta,
                    const char *arquivo_saida) {
  INDICE **indices;
  FILE *consulta = NULL;
  FILE *dados = NULL;
  FILE *saida = NULL;
  off_t *offsets = NULL;
  unsigned long total = 0;
  unsigned long long encontrados = 0;
  unsigned long capacidade = 0;
  int carregados = 0;
  long consultas = 0;
  long comparacoes = 0;
  double inicio = tempo_ms();
  double busca = 0, leitura = 0, escrita = 0;
  MARCA_CSV marca;
  dados = fopen(entrada, "rb");
  bool sucesso = quantidade_indices > 0 && dados != NULL &&
                 marca_csv(dados, &marca);
  double inicio_indices = tempo_ms();
  double validacao = inicio_indices - inicio;
  indices = calloc(quantidade_indices, sizeof(*indices));
  sucesso = sucesso && indices != NULL;
  while (sucesso && carregados < quantidade_indices) {
    int i = carregados;
    indices[i] = indice_carregar(arquivos_indice[i], leitor, &marca);
    sucesso = indices[i] != NULL;
    if (!sucesso) {
      fprintf(stderr, "indice invalido ou incompativel com a base: %s\n", arquivos_indice[i]);
    }
    if (sucesso) {
      carregados++;
      for (int j = 0; j < i; j++) {
        if (texto_comparar(indice_coluna(indices[i]), indice_coluna(indices[j])) == 0) {
          sucesso = false;
        }
      }
    }
  }
  double restauracao = tempo_ms() - inicio_indices;

  if (sucesso) {
    consulta = fopen(arquivo_consulta, "rb");
    sucesso = consulta != NULL && executar_consultas(consulta, indices,
        carregados, &offsets, &total, &capacidade, &encontrados, &consultas, &comparacoes, &busca);
  }
  if (sucesso && total > 1) {
    unsigned long unicos = 1;
    qsort(offsets, total, sizeof(*offsets), comparar_offsets);
    for (unsigned long i = 1; i < total; i++) {
      if (offsets[i] != offsets[unicos - 1]) {
        offsets[unicos++] = offsets[i];
      }
    }
    total = unicos;
  }
  if (sucesso) {
    saida = fopen(arquivo_saida, "wb");
    sucesso = saida != NULL &&
              exportacao_escrever(dados, saida, offsets, total, &leitura, &escrita);
  }
  if (saida != NULL) {
    double antes = tempo_ms();
    if (fclose(saida) != 0) {
      sucesso = false;
    }
    escrita += tempo_ms() - antes;
  }
  if (sucesso) {
    printf("STATUS=OK\nINDEX_COUNT=%d\nQUERY_KEYS=%ld\n"
           "SEARCH_COMPARISONS=%ld\nMATCHED_OFFSETS=%llu\n"
           "OUTPUT_RECORDS=%lu\nLOAD_INDEX_MS=%.6f\n"
           "VALIDATE_CSV_MS=%.6f\nRESTORE_INDEX_MS=%.6f\n"
           "SEARCH_MS=%.6f\nFETCH_MS=%.6f\nWRITE_MS=%.6f\nTOTAL_MS=%.6f\n",
           carregados, consultas, comparacoes, encontrados, total,
           restauracao, validacao, restauracao, busca, leitura, escrita, tempo_ms() - inicio);
  }
  if (consulta != NULL) {
    fclose(consulta);
  }
  if (dados != NULL) {
    fclose(dados);
  }
  for (int i = 0; i < carregados; i++) {
    indice_liberar(&indices[i]);
  }
  free(indices);
  free(offsets);
  return sucesso;
}
