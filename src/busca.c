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
  long a = *(const long *)primeiro;
  long b = *(const long *)segundo;

  if (a < b) {
    return -1;
  }
  return a > b;
}

static bool adicionar_offsets(POSICAO *posicao, long **offsets,
                              unsigned long *quantidade,
                              unsigned long *capacidade) {
  while (posicao != NULL) {
    if (*quantidade == *capacidade) {
      unsigned long nova_capacidade = *capacidade == 0 ? 128 : *capacidade * 2;
      long *novo_vetor = realloc(*offsets,
                                 nova_capacidade * sizeof(long));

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
                               long **offsets, unsigned long *total,
                               unsigned long *capacidade,
                               long *consultas, long *comparacoes, double *tempo_busca) {
  char *linha;

  while ((linha = csv_ler_linha(arquivo)) != NULL) {
    char *coluna;
    char *chave;
    bool encontrou_indice = false;
    int i;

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
        NO *no = arvore_buscar(arvore, chave);

        *tempo_busca += tempo_ms() - inicio;
        encontrou_indice = true;
        *comparacoes += arvore_comparacoes(arvore) - anteriores;
        if (!adicionar_offsets(no_consultar_posicoes(no), offsets, total, capacidade)) {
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
  long *offsets = NULL;
  unsigned long total = 0;
  unsigned long capacidade = 0;
  int carregados = 0;
  long consultas = 0;
  long comparacoes = 0;
  double inicio = tempo_ms();
  double busca = 0, leitura = 0, escrita = 0;
  unsigned long long resumo;
  dados = fopen(entrada, "rb");
  bool sucesso = quantidade_indices > 0 && dados != NULL &&
                 resumo_arquivo(dados, &resumo) && fseek(dados, 0, SEEK_SET) == 0;
  double inicio_indices = tempo_ms();
  double validacao = inicio_indices - inicio;
  indices = calloc(quantidade_indices, sizeof(*indices));
  sucesso = sucesso && indices != NULL;
  while (sucesso && carregados < quantidade_indices) {
    int i = carregados;
    indices[i] = indice_carregar(arquivos_indice[i], leitor, resumo);
    sucesso = indices[i] != NULL;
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
  double carga = validacao + restauracao;
  if (sucesso) {
    consulta = fopen(arquivo_consulta, "rb");
    sucesso = consulta != NULL && executar_consultas(consulta, indices,
        carregados, &offsets, &total, &capacidade, &consultas, &comparacoes, &busca);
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
           "SEARCH_COMPARISONS=%ld\nMATCHED_OFFSETS=%lu\n"
           "OUTPUT_RECORDS=%lu\nLOAD_INDEX_MS=%.6f\n"
           "VALIDATE_CSV_MS=%.6f\nRESTORE_INDEX_MS=%.6f\n"
           "SEARCH_MS=%.6f\nFETCH_MS=%.6f\nWRITE_MS=%.6f\nTOTAL_MS=%.6f\n",
           carregados, consultas, comparacoes, total, total,
           carga, validacao, restauracao, busca, leitura, escrita, tempo_ms() - inicio);
  } else {
    printf("STATUS=ERROR\nERRO=busca\n");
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
