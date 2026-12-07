#include "indice.h"

#include "leitores/csv.h"

#include <stdio.h>
#include <sys/stat.h>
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

/* As duas pontas não se sobrepõem em arquivos menores que 128 KiB. */
static bool hash_trecho(FILE *arquivo, size_t tamanho, unsigned long long *hash) {
  unsigned char bloco[8192];
  while (tamanho > 0) {
    size_t n = tamanho < sizeof(bloco) ? tamanho : sizeof(bloco);
    if (fread(bloco, 1, n, arquivo) != n) {
      return false;
    }
    for (size_t i = 0; i < n; i++) {
      *hash ^= bloco[i];
      *hash *= 1099511628211ULL;
    }
    tamanho -= n;
  }
  return true;
}

bool marca_csv(FILE *arquivo, MARCA_CSV *marca) {
  struct stat info;
  const off_t limite = 65536;
  if (fstat(fileno(arquivo), &info) != 0 || info.st_size < 0) {
    return false;
  }
  marca->tamanho = info.st_size;
  marca->modificacao = info.st_mtim;
  marca->hash = 14695981039346656037ULL;
  off_t inicio = info.st_size < limite ? info.st_size : limite;
  off_t fim = info.st_size - inicio;
  if (fim > limite) {
    fim = limite;
  }
  return fseeko(arquivo, 0, SEEK_SET) == 0 &&
         hash_trecho(arquivo, inicio, &marca->hash) &&
         fseeko(arquivo, info.st_size - fim, SEEK_SET) == 0 &&
         hash_trecho(arquivo, fim, &marca->hash) &&
         fseeko(arquivo, 0, SEEK_SET) == 0;
}

static bool gravar_texto(FILE *arquivo, const char *texto) {
  unsigned long tamanho = (unsigned long)texto_tamanho(texto);

  return fwrite(&tamanho, sizeof(tamanho), 1, arquivo) == 1 &&
         fwrite(texto, 1, tamanho, arquivo) == tamanho;
}

static bool persistir(const char *nome, const INDICE *indice, const MARCA_CSV *marca) {
  FILE *arquivo = fopen(nome, "wb");
  const char assinatura[8] = "TRB2ID3";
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
            fwrite(&marca->tamanho, sizeof(marca->tamanho), 1, arquivo) == 1 &&
            fwrite(&marca->modificacao.tv_sec, sizeof(marca->modificacao.tv_sec), 1, arquivo) == 1 &&
            fwrite(&marca->modificacao.tv_nsec, sizeof(marca->modificacao.tv_nsec), 1, arquivo) == 1 &&
            fwrite(&marca->hash, sizeof(marca->hash), 1, arquivo) == 1 &&
            arvore_salvar(arquivo, indice->arvore);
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
  MARCA_CSV marca;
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
    return false;
  }
  arquivo = fopen(entrada, "rb");
  if (arquivo == NULL) {
    return false;
  }
  inicio_construcao = tempo_ms();
  if (!marca_csv(arquivo, &marca)) {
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
    off_t offset = ftello(arquivo);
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
  sucesso = persistir(arquivo_indice, &indice, &marca);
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
  }
  arvore_apagar(&indice.arvore);
  return sucesso;
}

INDICE *indice_carregar(const char *arquivo_indice,
                     const char *leitor, const MARCA_CSV *marca) {
  FILE *arquivo = fopen(arquivo_indice, "rb");
  char assinatura[8] = {0};
  char tipo_chave[16];
  char tipo_arvore[24];
  MARCA_CSV esperada;
  bool sucesso = false;

  if (arquivo == NULL) {
    return NULL;
  }
  if (fread(assinatura, 1, 8, arquivo) != 8 || assinatura[7] != 0 ||
      texto_comparar(assinatura, "TRB2ID3") != 0) {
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
    if (fread(&esperada.tamanho, sizeof(esperada.tamanho), 1, arquivo) == 1 &&
        esperada.tamanho == marca->tamanho &&
        fread(&esperada.modificacao.tv_sec, sizeof(esperada.modificacao.tv_sec), 1, arquivo) == 1 &&
        esperada.modificacao.tv_sec == marca->modificacao.tv_sec &&
        fread(&esperada.modificacao.tv_nsec, sizeof(esperada.modificacao.tv_nsec), 1, arquivo) == 1 &&
        esperada.modificacao.tv_nsec == marca->modificacao.tv_nsec &&
        fread(&esperada.hash, sizeof(esperada.hash), 1, arquivo) == 1 &&
        esperada.hash == marca->hash) {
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
