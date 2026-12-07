#ifndef BUSCA_H
#define BUSCA_H

#include <stdbool.h>

bool busca_executar(const char *leitor, const char *entrada,
                    char *const arquivos_indice[], int quantidade_indices,
                    const char *arquivo_consulta,
                    const char *arquivo_saida);

#endif
