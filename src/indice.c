#include "indice.h"

#include "leitores/csv.h"

#include <stdio.h>
#include <stdlib.h>
#include "texto.h"
#include "tempo.h"

struct indice_ {
  char leitor[24];
  char coluna[256];
  char caminho[1024];
  ARVORE *arvore;
};

static char delimitador_leitor(const char *leitor) {
  return texto_comparar(leitor, "nasa") == 0 ? ',' : ';';
}

/* Resumo de todos os bytes, inclusive quebras de linha e campos sem índice. */
bool resumo_arquivo(FILE *arquivo, unsigned long long *resumo) {
  unsigned char bloco[8192];
  size_t quantidade;
  *resumo = 14695981039346656037ULL;
  while ((quantidade = fread(bloco, 1, sizeof(bloco), arquivo)) > 0) {
    for (size_t i = 0; i < quantidade; i++) {
      *resumo ^= bloco[i];
      *resumo *= 1099511628211ULL;
    }
  }
  return !ferror(arquivo);
}

static bool gravar_texto(FILE *arquivo, const char *texto) {
  unsigned long tamanho = (unsigned long)texto_tamanho(texto);

  return fwrite(&tamanho, sizeof(tamanho), 1, arquivo) == 1 &&
         fwrite(texto, 1, tamanho, arquivo) == tamanho;
}

static bool persistir(const char *nome, const INDICE *indice, unsigned long long resumo) {
  FILE *arquivo = fopen(nome, "wb");
  const char assinatura[8] = "TRB2ID2";
  bool sucesso;

  if (arquivo == NULL) {
    return false;
  }
  sucesso = fwrite(assinatura, 1, 8, arquivo) == 8 &&
            gravar_texto(arquivo, indice->leitor) &&
            gravar_texto(arquivo, indice->caminho) &&
            gravar_texto(arquivo, indice->coluna) &&
            gravar_texto(arquivo, "texto") &&
            gravar_texto(arquivo, arvore_tipo(indice->arvore)) &&
            fwrite(&resumo, sizeof(resumo), 1, arquivo) == 1 &&
            arvore_salvar_no(arquivo, arvore_raiz(indice->arvore));
  if (fclose(arquivo) != 0) {
    sucesso = false;
  }
  return sucesso;
}

static bool ler_texto(FILE *arquivo, char *destino,
                      unsigned long capacidade) {
  unsigned long tamanho;

  if (fread(&tamanho, sizeof(tamanho), 1, arquivo) != 1 || tamanho == 0 ||
      tamanho >= capacidade || fread(destino, 1, tamanho, arquivo) != tamanho) {
    return false;
  }
  destino[tamanho] = '\0';
  return true;
}

bool indice_construir(const char *leitor, const char *entrada,
                      const char *tipo_arvore, const char *coluna,
                      const char *arquivo_indice, long limite) {
  FILE *arquivo = NULL;
  char *linha = NULL;
  char *proximo;
  char *campo;
  long indice_coluna = 0;
  char delimitador = delimitador_leitor(leitor);
  unsigned long long resumo;
  long registros = 0;
  INDICE indice = {0};
  double inicio_construcao;
  double fim_construcao;
  double inicio_gravacao;
  double fim_gravacao;
  bool sucesso = false;

  if ((texto_comparar(leitor, "nasa") != 0 && texto_comparar(leitor, "datatran") != 0) ||
      (texto_comparar(tipo_arvore, "abb") != 0 && texto_comparar(tipo_arvore, "avl") != 0 &&
       texto_comparar(tipo_arvore, "rubro_negra") != 0)) {
    printf("STATUS=ERROR\nERRO=leitor_ou_arvore_invalida\n");
    return false;
  }
  arquivo = fopen(entrada, "rb");
  if (arquivo == NULL) {
    printf("STATUS=ERROR\nERRO=input\n");
    return false;
  }
  inicio_construcao = tempo_ms();
  if (!resumo_arquivo(arquivo, &resumo) || fseek(arquivo, 0, SEEK_SET) != 0) {
    fclose(arquivo);
    return false;
  }
  linha = csv_ler_linha(arquivo);
  proximo = linha;
  while ((campo = csv_campo(&proximo, delimitador)) != NULL &&
         texto_comparar(campo, coluna) != 0) {
    indice_coluna++;
  }
  bool achou = campo != NULL;
  free(linha);
  if (!achou || texto_tamanho(coluna) >= sizeof(indice.coluna) ||
      texto_tamanho(entrada) >= sizeof(indice.caminho)) {
    fclose(arquivo);
    printf("STATUS=ERROR\nERRO=coluna_ou_caminho\n");
    return false;
  }
  indice.arvore = arvore_criar(tipo_arvore);
  if (indice.arvore == NULL) {
    fclose(arquivo);
    return false;
  }
  texto_copiar(indice.leitor, leitor);
  texto_copiar(indice.coluna, coluna);
  texto_copiar(indice.caminho, entrada);
  while (limite == 0 || registros < limite) {
    long offset = ftell(arquivo);
    linha = csv_ler_linha(arquivo);
    if (linha == NULL) {
      if (!feof(arquivo)) {
        fclose(arquivo);
        arvore_apagar(&indice.arvore);
        return false;
      }
      break;
    }
    proximo = linha;
    for (long i = 0; i <= indice_coluna; i++) {
      campo = csv_campo(&proximo, delimitador);
      if (campo == NULL) {
        break;
      }
    }
    sucesso = campo != NULL && arvore_inserir(indice.arvore, campo, offset);
    free(linha);
    if (!sucesso) {
      fclose(arquivo);
      arvore_apagar(&indice.arvore);
      return false;
    }
    registros++;
  }
  if (ferror(arquivo)) {
    fclose(arquivo);
    arvore_apagar(&indice.arvore);
    return false;
  }
  fim_construcao = tempo_ms();
  fclose(arquivo);

  inicio_gravacao = tempo_ms();
  sucesso = persistir(arquivo_indice, &indice, resumo);
  fim_gravacao = tempo_ms();
  if (sucesso) {
    printf("STATUS=OK\nTREE=%s\nKEY=%s\nINPUT_RECORDS=%ld\n"
           "INDEXED_RECORDS=%ld\nDISTINCT_KEYS=%ld\nTREE_HEIGHT=%d\n"
           "INSERT_COMPARISONS=%ld\nROTATIONS=%ld\nRECOLORS=%ld\n"
           "BUILD_MS=%.3f\nSAVE_INDEX_MS=%.3f\n",
           tipo_arvore, coluna, registros, registros,
           arvore_distintas(indice.arvore), arvore_altura(indice.arvore),
           arvore_comparacoes(indice.arvore), arvore_rotacoes(indice.arvore),
           arvore_recores(indice.arvore),
           fim_construcao - inicio_construcao,
           fim_gravacao - inicio_gravacao);
  } else {
    printf("STATUS=ERROR\nERRO=gravacao_indice\n");
  }
  arvore_apagar(&indice.arvore);
  return sucesso;
}

INDICE *indice_carregar(const char *arquivo_indice,
                     const char *leitor, unsigned long long resumo) {
  FILE *arquivo = fopen(arquivo_indice, "rb");
  char assinatura[8] = {0};
  char tipo_chave[16];
  char tipo_arvore[24];
  unsigned long long esperado;
  bool sucesso = false;

  if (arquivo == NULL) {
    return NULL;
  }
  if (fread(assinatura, 1, 8, arquivo) != 8 || assinatura[7] != 0 ||
      texto_comparar(assinatura, "TRB2ID2") != 0) {
    fclose(arquivo);
    return NULL;
  }
  INDICE *indice = calloc(1, sizeof(*indice));
  if (indice == NULL) {
    fclose(arquivo);
    return NULL;
  }
  if (ler_texto(arquivo, indice->leitor, sizeof(indice->leitor)) &&
      ler_texto(arquivo, indice->caminho, sizeof(indice->caminho)) &&
      ler_texto(arquivo, indice->coluna, sizeof(indice->coluna)) &&
      ler_texto(arquivo, tipo_chave, sizeof(tipo_chave)) &&
      ler_texto(arquivo, tipo_arvore, sizeof(tipo_arvore)) &&
      texto_comparar(tipo_chave, "texto") == 0 && texto_comparar(indice->leitor, leitor) == 0 &&
      (texto_comparar(tipo_arvore, "abb") == 0 || texto_comparar(tipo_arvore, "avl") == 0 ||
       texto_comparar(tipo_arvore, "rubro_negra") == 0)) {
    if (fread(&esperado, sizeof(esperado), 1, arquivo) == 1 && esperado == resumo) {
      indice->arvore = arvore_criar(tipo_arvore);
      sucesso = indice->arvore != NULL && arvore_carregar(arquivo, indice->arvore) &&
                fgetc(arquivo) == EOF && !ferror(arquivo);
    }
  }
  fclose(arquivo);
  if (!sucesso) {
    indice_liberar(&indice);
  }
  return indice;
}

const char *indice_coluna(const INDICE *indice) {
  return indice == NULL ? NULL : indice->coluna;
}

ARVORE *indice_arvore(const INDICE *indice) {
  return indice == NULL ? NULL : indice->arvore;
}

void indice_liberar(INDICE **indice) {
  if (indice != NULL && *indice != NULL) {
    arvore_apagar(&(*indice)->arvore);
    free(*indice);
    *indice = NULL;
  }
}
