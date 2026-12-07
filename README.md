# Trabalho 2 — Árvores de Busca

## Compilação

`make` gera o executável `trabalho`. Os leitores reconhecem `nasa` (CSV separado por vírgula) e `datatran` (CSV separado por ponto e vírgula). Os campos do DATATRAN são indexados como aparecem no arquivo, incluindo vírgulas decimais.

## Exemplos

Os CSVs usados nos exemplos estão em `dados/`; `indices/` e `resultados/` também estão incluídos.

```sh
./trabalho --mode index --reader nasa --input dados/asteroids.csv --tree avl --key year --index indices/nasa_year.idx --limit 0
./trabalho --mode index --reader nasa --input dados/asteroids.csv --tree rubro_negra --key on_sentry_list --index indices/nasa_sentry.idx --limit 0
./trabalho --mode search --reader nasa --input dados/asteroids.csv --index indices/nasa_year.idx --query consultas/nasa_simples.txt --output resultados/nasa_simples.csv
./trabalho --mode search --reader nasa --input dados/asteroids.csv --index indices/nasa_year.idx --index indices/nasa_sentry.idx --query consultas/nasa_complexa.txt --output resultados/nasa_complexa.csv

./trabalho --mode index --reader datatran --input dados/datatran2026.csv --tree avl --key uf --index indices/datatran_uf.idx --limit 0
./trabalho --mode index --reader datatran --input dados/datatran2026.csv --tree rubro_negra --key mortos --index indices/datatran_mortos.idx --limit 0
./trabalho --mode search --reader datatran --input dados/datatran2026.csv --index indices/datatran_uf.idx --query consultas/datatran_simples.txt --output resultados/datatran_simples.csv
./trabalho --mode search --reader datatran --input dados/datatran2026.csv --index indices/datatran_uf.idx --index indices/datatran_mortos.idx --query consultas/datatran_complexa.txt --output resultados/datatran_complexa.csv
```

## Organização

- `src/` reúne o código C e os headers. Os caminhos de módulos abaixo são relativos a essa pasta.
- `dados/`, `consultas/`, `indices/` e `resultados/` contêm os arquivos usados pelos comandos de exemplo.
- `experimentos/` reúne os testes, as amostras e as medições. O fonte LaTeX e o PDF ficam em `relatorio/`.

## Código

- `tads/arvore.h` e `tads/arvore.c`: interface comum, nós, listas de offsets e persistência em pré-ordem. Os TADs de inserção estão em `tads/abb.c`, `tads/avl.c` e `tads/rubro_negra.c`. A altura é medida em níveis, com árvore vazia de altura zero.
- `leitores/csv.h` e `leitores/csv.c`: leitura dinâmica de linhas, separação CSV com aspas e seleção de colunas do cabeçalho.
- `indice.h` e `indice.c`: leitura sequencial durante a indexação, inserção na árvore, cálculo da impressão digital da base e persistência/restauração dos metadados e da topologia.
- `consultas/consulta.h` e `consultas/consulta.c`: interpretação de cada linha `KEY|coluna|valor`.
- `busca.h` e `busca.c`: busca em um ou mais índices e união/deduplicação de offsets.
- `exportacao/exportacao.h` e `exportacao/exportacao.c`: recuperação direta das linhas pelos offsets e gravação da saída.
- `main.c`: interpretação de argumentos e encaminhamento para indexação ou busca.
- `Makefile`: compilação do programa.
- `consultas/`: consultas de exemplo para cada leitor.

As notas de ABB orientam a comparação de chaves e a descida até uma folha. A AVL aplica as rotações simples e duplas. A rubro-negra segue as três correções da variante inclinada à esquerda apresentada em aula. A lista de offsets preserva todas as linhas com a mesma chave.

A busca calcula uma marca do CSV uma vez por execução: tamanho, instante da última modificação (segundos e nanossegundos) e FNV-1a dos primeiros e últimos 64 KiB. Uma alteração no meio que conserve o tamanho e o instante pode escapar à verificação. Reconstrua os índices com os comandos acima se copiar, extrair ou modificar a base e o instante mudar. O formato binário usa os tipos nativos da máquina.

`VALIDATE_CSV_MS` mede a leitura dos metadados e das extremidades. `LOAD_INDEX_MS` mede a carga dos arquivos de índice, incluindo seus cabeçalhos e a restauração das árvores. `RESTORE_INDEX_MS` é outro nome para a mesma medida. `MATCHED_OFFSETS` conta todas as ocorrências, inclusive para chaves repetidas, e `OUTPUT_RECORDS` conta as posições únicas. Linhas em branco no arquivo de consultas são ignoradas. As posições têm tipo `off_t` de 64 bits; o acesso usa `ftello` e `fseeko`.

## Experimentos e relatório

`experimentos/medir.py` registra as 10 repetições por árvore nas amostras de 1.000, 10.000 e tamanho completo. Ele usa semente fixa 2026, embaralha cada amostra uma vez para comparar as árvores com os mesmos registros e alterna a ordem dos métodos. Os dados DATATRAN são lidos em Latin-1, conforme o material do Trabalho 1.

Os dados brutos estão em `experimentos/medicoes.csv`; `resumo.csv` contém médias e desvios padrão; `teste_t_pareado.csv` contém duas configurações representativas; `validacao.csv` registra a igualdade das saídas; e `ambiente.json` registra o ambiente e as opções de compilação. Os 420 lotes de busca (42 arquivos de consulta em dez repetições) tiveram saídas iguais entre ABB, AVL e rubro-negra.

O relatório tem fonte LaTeX em `relatorio/relatorio.tex` e PDF em `relatorio/relatorio_trabalho2.pdf`. O auxiliar `experimentos/gerar_relatorio.py` atualiza a fonte LaTeX a partir dos CSVs e compila o PDF.


A busca complexa compara designação e nome na NASA e latitude e UF na DATATRAN. O gerador do relatório usa SciPy para calcular o valor-p bilateral. As amostras em `experimentos/dados/` podem ser recriadas a partir das duas bases originais.

Para reproduzir a validação adicional e a coleta, a partir da raiz do projeto:

```sh
make
python3 experimentos/testar.py
python3 experimentos/medir.py
python3 experimentos/gerar_relatorio.py
```

Os tempos são medidos com `clock_gettime(CLOCK_MONOTONIC)`. O relatório usa o tempo das chamadas à busca na árvore para comparar métodos. Leitura de consultas, coleta e ordenação de offsets entram no total.
