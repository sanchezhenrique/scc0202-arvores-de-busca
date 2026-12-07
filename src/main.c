#include "busca.h"
#include "indice.h"

#include <stdio.h>
#include <stdlib.h>
#include "texto.h"


typedef struct {
  char *modo;
  char *leitor;
  char *entrada;
  char *arvore;
  char *coluna;
  char *consulta;
  char *saida;
  char **indices;
  int quantidade_indices;
  long limite;
} OPCOES;

static bool ler_opcoes(int argc, char **argv, OPCOES *opcoes) {
  int i;

  for (i = 1; i < argc; i++) {
    char *nome = argv[i];
    char *valor;

    if (i + 1 >= argc) {
      return false;
    }
    valor = argv[++i];
    if (texto_comparar(nome, "--mode") == 0) {
      opcoes->modo = valor;
    } else if (texto_comparar(nome, "--reader") == 0) {
      opcoes->leitor = valor;
    } else if (texto_comparar(nome, "--input") == 0) {
      opcoes->entrada = valor;
    } else if (texto_comparar(nome, "--tree") == 0) {
      opcoes->arvore = valor;
    } else if (texto_comparar(nome, "--key") == 0) {
      opcoes->coluna = valor;
    } else if (texto_comparar(nome, "--index") == 0) {
      opcoes->indices[opcoes->quantidade_indices++] = valor;
    } else if (texto_comparar(nome, "--query") == 0) {
      opcoes->consulta = valor;
    } else if (texto_comparar(nome, "--output") == 0) {
      opcoes->saida = valor;
    } else if (texto_comparar(nome, "--limit") == 0) {
      char *fim;
      opcoes->limite = strtol(valor, &fim, 10);
      if (*valor == '\0' || *fim != '\0' || opcoes->limite < 0) {
        return false;
      }
    } else {
      return false;
    }
  }
  return opcoes->modo != NULL && opcoes->leitor != NULL &&
         opcoes->entrada != NULL;
}

static bool executar(const OPCOES *opcoes) {
  if (texto_comparar(opcoes->modo, "index") == 0 && opcoes->arvore != NULL &&
      opcoes->coluna != NULL && opcoes->quantidade_indices == 1 &&
      texto_comparar(opcoes->entrada, opcoes->indices[0]) != 0) {
    return indice_construir(opcoes->leitor, opcoes->entrada, opcoes->arvore,
                            opcoes->coluna, opcoes->indices[0], opcoes->limite);
  }
  if (texto_comparar(opcoes->modo, "search") == 0 && opcoes->consulta != NULL &&
      opcoes->saida != NULL && texto_comparar(opcoes->saida, opcoes->entrada) != 0 &&
      texto_comparar(opcoes->saida, opcoes->consulta) != 0) {
    for (int i = 0; i < opcoes->quantidade_indices; i++) {
      if (texto_comparar(opcoes->indices[i], opcoes->saida) == 0) {
        return false;
      }
    }
    return busca_executar(opcoes->leitor, opcoes->entrada, opcoes->indices,
                          opcoes->quantidade_indices, opcoes->consulta,
                          opcoes->saida);
  }
  printf("STATUS=ERROR\nERRO=argumentos_incompativeis\n");
  return false;
}

int main(int argc, char **argv) {
  OPCOES opcoes = {0};

  char *indices[argc];
  opcoes.indices = indices;
  if (!ler_opcoes(argc, argv, &opcoes)) {
    printf("STATUS=ERROR\nERRO=argumentos\n");
    return EXIT_FAILURE;
  }
  return executar(&opcoes) ? EXIT_SUCCESS : EXIT_FAILURE;
}
