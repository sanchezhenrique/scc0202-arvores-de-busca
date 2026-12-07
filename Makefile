CC = cc
CFLAGS = -std=c99 -Wall -Wextra -Wpedantic -O2

FONTES = $(addprefix src/,tads/abb.c tads/avl.c tads/rubro_negra.c texto.c main.c tads/arvore.c indice.c busca.c \
         leitores/csv.c consultas/consulta.c exportacao/exportacao.c)
HEADERS = $(wildcard src/*.h src/*/*.h src/tads/interno/*.h)

trabalho: $(FONTES) $(HEADERS)
	$(CC) -D_FILE_OFFSET_BITS=64 -D_POSIX_C_SOURCE=200809L $(CFLAGS) $(FONTES) -o trabalho

clean:
	rm -f trabalho

.PHONY: clean
