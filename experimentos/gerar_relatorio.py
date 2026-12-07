"""Monta o relatório PDF usando as medições registradas pelo experimento."""

import csv
import json
import os
import re
import shutil
import subprocess
from scipy.stats import t as distribuicao_t


def ler_csv(nome):
    with open(nome, newline="", encoding="utf-8") as arquivo:
        return list(csv.DictReader(arquivo))


def escapar(texto):
    substituicoes = {
        "\\": r"\textbackslash{}", "&": r"\&", "%": r"\%",
        "$": r"\$", "#": r"\#", "_": r"\_", "{": r"\{",
        "}": r"\}", "~": r"\textasciitilde{}", "^": r"\textasciicircum{}",
    }
    return "".join(substituicoes.get(caractere, caractere)
                   for caractere in texto)


def encontrar(resumo, leitor, etapa, arvore, tamanho=None,
              consultas=None, coluna=None):
    for linha in resumo:
        if (linha["READER"] == leitor and linha["ETAPA"] == etapa and
                linha["TREE"] == arvore and
                (tamanho is None or int(linha["TAMANHO"]) == tamanho) and
                (consultas is None or int(linha["CONSULTAS"]) == consultas) and
                (coluna is None or linha["COLUNA"] == coluna)):
            return linha
    return None


def inteiro(valor):
    return f"{int(float(valor)):,}".replace(",", ".")


def tabela(cabecalhos, linhas):
    terminador = " " + chr(92) * 2
    formato = "".join("l" for _ in cabecalhos)
    texto = [r"\begin{center}", r"\scriptsize",
             r"\begin{tabular}{" + formato + "}", r"\toprule",
             " & ".join(cabecalhos) + terminador, r"\midrule"]
    texto.extend(" & ".join((inteiro(celula) if isinstance(celula, int) else str(celula).replace(".", ",")) for celula in linha) + terminador
                 for linha in linhas)
    texto.extend([r"\bottomrule", r"\end{tabular}", r"\end{center}"])
    return "\n".join(texto)


def grafico(resumo, leitor, etapa, tamanho, consultas, coluna, legenda,
            rotulos, valores):
    arvores = ("abb", "avl", "rubro_negra")
    tons = ("black", "gray!65", "gray!25")
    dados = []
    for rotulo, valor in zip(rotulos, valores):
        serie = []
        for arvore in arvores:
            tamanho_linha = valor if etapa == "BUILD" else tamanho
            consultas_linha = None if etapa == "BUILD" else valor
            linha = encontrar(resumo, leitor, etapa, arvore, tamanho_linha,
                              consultas_linha, coluna)
            metrica = "BUILD_MS_MEDIA" if etapa == "BUILD" else "SEARCH_MS_MEDIA"
            serie.append(float(linha[metrica]) if linha else 0.0)
        dados.append(serie)

    maior = max([max(serie) for serie in dados] + [0.001])
    altura_maxima = 47.0
    largura_barra = 4.2
    passo_grupo = 25 if len(dados) > 3 else 38
    inicio_x = 30
    codigo = [r"\begin{center}", r"\setlength{\unitlength}{1mm}",
              r"\begin{picture}(145,72)",
              r"\put(20,12){\line(1,0){120}}",
              r"\put(20,12){\line(0,1){50}}",
              r"\put(20,65){\makebox(0,0)[l]{\scriptsize " +
              "Máximo: {:.3f} ms".format(maior).replace(".", ",") + "}}",
              r"\put(20,68){\makebox(0,0)[l]{\scriptsize Tempo (ms)}}"]
    for fracao in (0, 0.5, 1):
        y = 12 + fracao * altura_maxima
        codigo.append(r"\put(20,{}){{\line(-1,0){{2}}}}".format(y))
        codigo.append(r"\put(17,{}){{\makebox(0,0)[r]{{\scriptsize {}}}}}".format(
            y, f"{fracao * maior:.3f}".replace(".", ",")))
    for grupo, serie in enumerate(dados):
        centro = inicio_x + grupo * passo_grupo
        for indice, valor in enumerate(serie):
            x = centro + indice * 5
            h = altura_maxima * valor / maior
            codigo.append(
                r"\put({},{}){{\color{{{}}}\rule{{{}mm}}{{{:.2f}mm}}}}".format(
                    x, 12, tons[indice], largura_barra, h))
        codigo.append(r"\put({},{}){{\makebox(0,0){{\scriptsize {}}}}}".format(
            centro + 5, 7, escapar(rotulos[grupo])))
    legenda_x = 35
    for indice, arvore in enumerate(arvores):
        x = legenda_x + indice * 34
        codigo.append(r"\put({},{}){{\color{{{}}}\rule{{4mm}}{{3mm}}}}".format(
            x, 0, tons[indice]))
        codigo.append(r"\put({},{}){{\makebox(0,0)[l]{{\scriptsize {}}}}}".format(
            x + 5, 1, ("ABB", "AVL", "RN")[indice]))
    codigo.extend([r"\end{picture}", r"\end{center}"])
    return "\n".join(codigo)


def fazer_relatorio():
    resumo = ler_csv("experimentos/resumo.csv")
    testes = ler_csv("experimentos/teste_t_pareado.csv")
    validacao = ler_csv("experimentos/validacao.csv")
    assert len(validacao) == 1260 and all(r["SAIDAS_IGUAIS"] == "1" for r in validacao)
    with open("experimentos/ambiente.json", encoding="utf-8") as arquivo:
        ambiente = json.load(arquivo)
    bases = {"nasa": "asteroid_designation", "datatran": "latitude"}
    nomes = {"abb": "ABB", "avl": "AVL", "rubro_negra": "RN"}
    totais = {b: max(int(r["TAMANHO"]) for r in resumo if r["READER"] == b) for b in bases}

    def media_dp(linha, campo, casas=3):
        return (f'{float(linha[campo + "_MEDIA"]):.{casas}f}' + r" $\pm$ " +
                f'{float(linha[campo + "_DP"]):.{casas}f}')

    partes = [r"""\documentclass[a4paper,11pt]{article}
\usepackage[utf8]{inputenc}
\usepackage[T1]{fontenc}
\usepackage[brazil]{babel}
\usepackage{lmodern}
\usepackage[margin=2.1cm]{geometry}
\usepackage{amsmath,amssymb,booktabs,longtable,array}
\usepackage{fancyvrb,xcolor,url}
\setlength{\parskip}{0.35em}
\setlength{\parindent}{1.2em}
\setlength{\emergencystretch}{2em}
\renewcommand{\arraystretch}{1.1}
\raggedbottom
\newcommand{\codigo}[1]{\texttt{\detokenize{#1}}}
\title{Projeto 2 -- Árvores de Busca\\
\large Relatório técnico e experimental}
\author{\small Rafael Tiosso Brancalhão -- 17921072\\
\small Henrique Alcici Sanchez -- 17895852\\[0.3em]
\small SCC0202 -- Algoritmos e Estruturas de Dados I}
\date{}
\begin{document}
\maketitle

\section{Funcionamento do programa}
O programa \codigo{trabalho}, escrito em C, tem dois modos. Em \codigo{index}, lê um CSV, insere as chaves e suas posições na árvore escolhida e grava o índice. Em \codigo{search}, carrega um ou mais índices, procura as chaves da consulta e grava os registros encontrados no formato original.

O mesmo executável atende às 89.227 aproximações de asteroides da NASA e aos 48.712 acidentes da DATATRAN. A opção \codigo{--reader} seleciona o delimitador: vírgula para \codigo{nasa} e ponto e vírgula para \codigo{datatran}. A ordem das chaves é lexicográfica, inclusive para colunas numéricas. Por exemplo, 10 precede 2. As consultas comparam o texto por igualdade exata. Assim, uma latitude mantém a vírgula decimal e um campo vazio também pode ser consultado.

\section{Organização do código}
{\small
\begin{longtable}{@{}p{3.7cm}p{12.3cm}@{}}
\toprule Módulo em \codigo{src/} & Responsabilidade\\\midrule
\endhead
\bottomrule\endfoot
\codigo{main.c} & Lê os argumentos e seleciona o modo de execução.\\
\codigo{leitores/csv.c} & Lê uma linha e separa os campos, respeitando as aspas do CSV.\\
\codigo{tads/} & Reúne os três TADs de árvore, a interface comum e o módulo de listas de offsets.\\
\codigo{indice.c} & Constrói o índice sobre a coluna escolhida, verifica a base e restaura a árvore gravada.\\
\codigo{consultas/} e \codigo{busca.c} & Interpretam cada consulta e reúnem as posições encontradas nos índices.\\
\codigo{exportacao/} & Copia o cabeçalho e recupera cada linha pelo seu offset.\\
\end{longtable}
}
Os TADs são opacos. O índice é definido em \codigo{indice.c}. Cada árvore é um TAD próprio, com tipo e nó privados e as mesmas operações, acessado por uma interface comum. Só a lista de offsets é compartilhada. Optamos por repetir em cada TAD a gravação e a carga com pilha explícita para que cada módulo manipule apenas seu próprio nó. As funções adaptadoras ligam os tipos privados à tabela de operações da interface comum. Os módulos clientes recebem ponteiros e usam as funções dos cabeçalhos públicos para consultar ou liberar os dados.

\section{Estruturas implementadas}
Cada árvore guarda um nó por chave distinta. O nó mantém o início e o fim de uma lista de offsets. Por exemplo, se dois acidentes têm a mesma latitude, a segunda inserção acrescenta uma posição ao fim da lista. A busca por essa latitude recupera os dois acidentes.

Na indexação, o leitor procura a coluna no cabeçalho. Antes de ler cada registro, guarda a posição com \texttt{ftello}. O leitor separa os campos até a coluna desejada no espaço da própria linha. Reconhece aspas, delimitadores dentro de campos e aspas duplicadas. Um campo vazio também pode ser chave. Cada linha é liberada após a inserção.

\subsection{As três árvores}
Na ABB, uma comparação decide se a busca termina ou continua pelo filho esquerdo ou direito. Uma chave nova ocupa uma posição livre. Na AVL, a inserção também atualiza as alturas no caminho de volta à raiz. Se a diferença entre as alturas dos filhos chega a dois, uma rotação simples corrige um ramo externo. Para um ramo interno, a primeira rotação alinha o filho e a segunda corrige o ancestral. A altura conta níveis: a árvore vazia tem altura zero e uma folha tem altura um.

A rubro-negra (RN) segue a variante inclinada à esquerda das notas de aula. Uma ligação vermelha isolada à direita pede rotação à esquerda. Duas vermelhas seguidas à esquerda pedem rotação à direita. Com os dois filhos vermelhos, invertem-se as cores. O procedimento termina com a raiz preta. Cada rotação elementar e cada mudança efetiva de cor têm seu próprio incremento no contador.

Na criação, o programa seleciona uma tabela de operações para o tipo escolhido. A ABB acompanha a profundidade durante a inserção e mantém uma única altura para a árvore. A AVL guarda a altura em cada nó. A rubro-negra guarda a cor e calcula a altura por percurso iterativo. Cada árvore implementa a busca por igualdade e devolve a lista de posições da chave.

\subsection{Como salvar a árvore}
O índice binário identifica o leitor, o caminho da base, a coluna, o tipo da chave e a árvore. O tipo gravado é sempre texto, inclusive para colunas numéricas. Em pré-ordem, grava a chave, a altura, a cor, os offsets e um marcador para cada filho ausente. A carga usa esses marcadores para ligar novamente os nós na mesma posição. Uma pilha explícita também atende à ABB que cresce como uma lista.

O índice guarda o tamanho do CSV além de um resumo FNV-1a das extremidades. São lidos até 64 KiB no começo e até 64 KiB no fim, sem sobreposição. Em bases grandes, os bytes do meio só são lidos se uma consulta selecionar esses registros. Uma alteração fora das amostras com o tamanho preservado pode passar despercebida.

\subsection{Busca e exportação}
Cada linha \texttt{KEY|coluna|valor} escolhe a árvore da coluna. A busca simples usa um índice. A complexa reúne os resultados de dois ou mais índices de colunas distintas. No primeiro encontro com uma chave, a busca copia suas posições para um vetor. Repetir a chave ainda conta como busca, mas a marca no nó evita copiar a lista novamente. A marca dura apenas durante aquela execução.

Uma dificuldade é que consultas em colunas diferentes podem alcançar a mesma linha. Ordenar os offsets coloca essas ocorrências lado a lado. Uma passagem pelo vetor deixa uma posição de cada grupo. A exportação copia o cabeçalho e, para cada offset restante, usa \texttt{fseeko}, lê a linha, escreve e libera o espaço. Assim, mesmo quando todos os registros aparecem, só uma linha de dados precisa ficar na memória.

\subsection{Custos}
Sejam $n$ o número de registros indexados, $d$ o de chaves distintas e $h$ a altura. Inserir e buscar custam $O(h)$ comparações. Se duas chaves têm um prefixo comum longo, a comparação textual também percorre esse prefixo. Na ABB, a ordem aleatória das chaves distintas dá altura esperada $O(\log(d+1))$. Em ordem crescente, a altura chega a $d$ e construir o índice pode custar $O(n d)$. Na AVL e na RN, a construção custa $O(n\log(d+1))$ comparações no pior caso. A memória do índice é proporcional aos $n$ offsets, aos $d$ nós e aos bytes das chaves distintas.

Para $q$ consultas, há até $O(qh)$ comparações na árvore. A seleção da coluna percorre até $p$ índices por consulta. Se $k$ posições são reunidas, a ordenação por comparação custa tipicamente $O(k\log k)$ e a compactação custa $O(k)$. O vetor usa $O(k)$ posições. Para $u$ posições únicas há $u$ acessos diretos e a cópia dos bytes dessas linhas. A validação lê no máximo 128 KiB por lote.

\newpage
\section{Compilação e exemplos de execução}
O comando \codigo{make} gera o executável na raiz do projeto. A opção \codigo{--limit 0} indexa todas as linhas de dados. Os exemplos usam os arquivos das pastas \codigo{dados/} e \codigo{consultas/}.

\subsection{NASA -- busca simples}
O primeiro comando constrói uma AVL pela coluna \codigo{year}. O segundo recupera as aproximações dos dois anos informados na consulta.
\begin{Verbatim}[fontsize=\small,frame=single]
./trabalho --mode index --reader nasa --input dados/asteroids.csv \
  --tree avl --key year --index indices/nasa_year.idx --limit 0
./trabalho --mode search --reader nasa --input dados/asteroids.csv \
  --index indices/nasa_year.idx --query consultas/nasa_simples.txt \
  --output resultados/nasa_simples.csv
\end{Verbatim}
\textbf{Consulta}
\begin{Verbatim}[fontsize=\small,frame=single]
KEY|year|2020
KEY|year|2021
\end{Verbatim}
\textbf{Resultado.} Foram gravados 7.555 registros. Cada linha mantém as colunas e o delimitador da base de asteroides.

\subsection{DATATRAN -- busca complexa}
São necessários dois índices, um para a unidade da federação e outro para o número de mortos. A consulta seleciona os acidentes em Minas Gerais ou com exatamente uma morte.
\begin{Verbatim}[fontsize=\small,frame=single]
./trabalho --mode index --reader datatran --input dados/datatran2026.csv \
  --tree avl --key uf --index indices/datatran_uf.idx --limit 0
./trabalho --mode index --reader datatran --input dados/datatran2026.csv \
  --tree rubro_negra --key mortos --index indices/datatran_mortos.idx
./trabalho --mode search --reader datatran --input dados/datatran2026.csv \
  --index indices/datatran_uf.idx --index indices/datatran_mortos.idx \
  --query consultas/datatran_complexa.txt \
  --output resultados/datatran_complexa.csv
\end{Verbatim}
\textbf{Consulta}
\begin{Verbatim}[fontsize=\small,frame=single]
KEY|uf|MG
KEY|mortos|1
\end{Verbatim}
\textbf{Resultado.} Foram gravados 9.017 acidentes. Um acidente de Minas Gerais com uma morte entra uma única vez na saída. O \codigo{README.md} também apresenta a busca complexa na NASA e a busca simples na DATATRAN.

\newpage
\section{Planejamento experimental}
As amostras contêm 1.000, 10.000 e todos os registros (89.227 na NASA e 48.712 na DATATRAN). Em cada tamanho, as três árvores recebem a mesma ordem embaralhada. A semente da amostra é $2026+t+l$, com $t=0$ na base completa e $l$ igual ao comprimento do nome do leitor. A semente das consultas é $2026+t+13l$. Sorteiam-se valores da amostra. A cada dez posições, a de índice 7 recebe um valor ausente. A repetição tem prioridade a cada 17 posições e reutiliza a última chave da mesma coluna.

A busca simples usa a designação do asteroide ou a latitude. Na complexa alternam-se designação e nome completo, ou latitude e \codigo{uf}. A coluna de estado reúne muitas linhas sob poucas chaves. As medições foram refeitas com o executável recompilado após a separação dos três TADs. Cada configuração teve dez repetições, alternando a ordem inicial das árvores. As saídas das três árvores coincidiram nas 420 comparações por lote e repetição, verificadas por SHA-256.

Os intervalos usam \texttt{clock\_gettime(CLOCK\_MONOTONIC)}. O tempo de busca soma só as chamadas para localizar as chaves na árvore. O total também inclui leitura da consulta, união dos offsets e preparação da saída. A validação ocorre antes de iniciar o cronômetro da carga. Os arquivos foram lidos em execuções sucessivas, sem esvaziar a cache ou isolar o processador.""",
    "Ambiente de execução: " + escapar(ambiente["processador"]) + ", " +
    escapar(ambiente["sistema"]) + ". Compilador " + escapar(ambiente["compilador"]) +
    r".\par Opções de compilação: \texttt{" + escapar(ambiente["opcoes_compilacao"]) + "}."]
    partes.append(r"""\subsection*{Leitura das tabelas}
Cada tempo é apresentado em milissegundos, com a média das dez execuções e o desvio padrão amostral, calculado com divisor nove. As contagens são médias de operações. Uma comparação corresponde à comparação de duas chaves, independentemente do número de caracteres examinados. Como o arquivo e a ordem das chaves são fixos, podem variar os tempos mesmo quando as contagens coincidem nas dez repetições.

Na construção, \codigo{BUILD_MS} inclui ler e validar a base e inserir os registros. A gravação da árvore é medida separadamente em \codigo{SAVE_INDEX_MS}. Na busca, \codigo{VALIDATE_CSV_MS} mede a conferência da base. \codigo{LOAD_INDEX_MS} mede apenas a carga dos índices. \codigo{RESTORE_INDEX_MS} registra o mesmo intervalo. Depois, \codigo{FETCH_MS} mede a recuperação das linhas e \codigo{WRITE_MS} mede a escrita. Os arquivos \codigo{medicoes.csv} e \codigo{resumo.csv}, em \codigo{experimentos/}, contêm os valores individuais e o resumo de cada configuração.""")
    for base, coluna in bases.items():
        tamanho = totais[base]
        partes.append(r"\newpage\section{Construção --- " + base.upper() + "}")
        partes.append("Coluna indexada: " + r"\texttt{" + escapar(coluna) +
                      r"}. A tabela apresenta média $\pm$ desvio padrão amostral em ms. "
                      "As contagens e alturas são médias das dez repetições. A diferença percentual usa a ABB no mesmo tamanho como referência.")
        linhas = []
        for n in (1000, 10000, tamanho):
            for arvore in nomes:
                r = encontrar(resumo, base, "BUILD", arvore, n, coluna=coluna)
                linhas.append([n, nomes[arvore], media_dp(r, "BUILD_MS", 2),
                              f'{float(r["DIF_PERCENTUAL_REF_ABB"]):+.1f}',
                              *[round(float(r[k + "_MEDIA"])) for k in
                                ("INSERT_COMPARISONS", "ROTATIONS", "RECOLORS", "TREE_HEIGHT")]])
        partes.append(tabela(["Registros","Árvore","Construção (ms)",r"$\Delta$ (\%)","Comparações","Rotações","Mudanças de cor","Altura"], linhas))
        partes.append(r"\subsection*{Tempo médio por número de registros}")
        partes.append(grafico(resumo, base, "BUILD", None, None, coluna, "",
                                                    ["1.000", "10.000", inteiro(tamanho)], [1000, 10000, tamanho]))
        abb = encontrar(resumo, base, "BUILD", "abb", tamanho, coluna=coluna)
        avl = encontrar(resumo, base, "BUILD", "avl", tamanho, coluna=coluna)
        partes.append(f'Na base completa, a ABB atingiu {int(float(abb["TREE_HEIGHT_MEDIA"]))} níveis e a AVL atingiu {int(float(avl["TREE_HEIGHT_MEDIA"]))}. '
                      'O tempo de construção inclui ler os dados e isolar a coluna. A contagem de comparações ajuda a distinguir o custo da descida na árvore do custo comum de leitura.')
        partes.append(r"\newpage\section{Buscas --- " + base.upper() + "}")
        partes.append(f"Base completa com {inteiro(tamanho)} registros. Cada célula de tempo mostra média e desvio padrão amostral em ms. A coluna seguinte traz a média de comparações.")
        for etapa, titulo, contagens in (("SEARCH_SIMPLES","Simples",[1,10,100,1000]),
                                        ("SEARCH_COMPLEXA","Complexa",[10,100,1000])):
            partes.append(r"\subsection*{" + titulo + "}")
            linhas = []
            for q in contagens:
                celulas = [q]
                for arvore in nomes:
                    r = encontrar(resumo, base, etapa, arvore, tamanho, q)
                    celulas.extend([media_dp(r, "SEARCH_MS", 5), round(float(r["SEARCH_COMPARISONS_MEDIA"]))])
                linhas.append(celulas)
            partes.append(tabela(["Chaves","ABB (ms)","Comp.","AVL (ms)","Comp.","RN (ms)","Comp."], linhas))
            partes.append(grafico(resumo, base, etapa, tamanho, None, coluna, "",
                                  list(map(inteiro, contagens)), contagens))
    partes.append(r"\newpage\section{Custo dos arquivos}")
    partes.append(r"Nas bases completas, para 1.000 chaves, os tempos a seguir são médias $\pm$ desvio padrão em ms. A leitura considera os registros únicos e o cabeçalho. A escrita inclui o fechamento da saída.")
    linhas = []
    for base in bases:
        for etapa, rotulo in [("SEARCH_SIMPLES","Simples"),("SEARCH_COMPLEXA","Complexa")]:
            for arvore in nomes:
                r = encontrar(resumo,base,etapa,arvore,totais[base],1000)
                linhas.append([base,rotulo,nomes[arvore],*[media_dp(r,k,2) for k in
                              ("LOAD_INDEX_MS","FETCH_MS","WRITE_MS","TOTAL_MS")]])
    partes.append(tabela(["Base","Busca","Árvore","Carga","Leitura","Escrita","Total"],linhas))
    partes.append(r"\subsection*{Validação do CSV e restauração dos índices}")
    partes.append(r"Nas bases completas, a tabela compara a validação da base com a carga dos índices. Mostra a média e o desvio padrão em ms para a AVL. A última coluna é a porcentagem do tempo total da execução dedicada à leitura de validação, calculada pela razão entre as médias.")
    linhas = []
    for base in bases:
        for etapa, q, n_indices in [("SEARCH_SIMPLES", 1, 1), ("SEARCH_SIMPLES", 1000, 1),
                                     ("SEARCH_COMPLEXA", 1000, 2)]:
            r = encontrar(resumo, base, etapa, "avl", totais[base], q)
            percentual = 100 * float(r["VALIDATE_CSV_MS_MEDIA"]) / float(r["TOTAL_MS_MEDIA"])
            linhas.append([base.upper(), q, n_indices, media_dp(r, "VALIDATE_CSV_MS", 2),
                           media_dp(r, "LOAD_INDEX_MS", 2), media_dp(r, "TOTAL_MS", 2),
                           f"{percentual:.1f}"])
    partes.append(tabela(["Base", "Chaves", "Índices", "Validar CSV", "Restaurar índices",
                          "Execução total", r"CSV/total (\%)"], linhas))
    for base in bases:
        r = encontrar(resumo, base, "SEARCH_SIMPLES", "avl", totais[base], 1)
        partes.append((f"Com uma chave na {base.upper()}, conferir a base levou "
                       f'{float(r["VALIDATE_CSV_MS_MEDIA"]):.2f} ms e restaurar a AVL levou '
                       f'{float(r["RESTORE_INDEX_MS_MEDIA"]):.2f} ms, em média.').replace(".", ",", 2))
    partes.append("O programa confere as extremidades uma vez por lote. Acrescentar chaves ao lote aproveita essa leitura. Na busca complexa, o mesmo resumo serve aos dois índices, enquanto cada árvore precisa ser restaurada separadamente.")
    partes.append(r"\newpage\section{Comparação estatística}")
    partes.append(r"Com 100 chaves, pareamos os tempos de busca pela repetição, na mesma base completa. Para $d_i=A_i-B_i$, calculamos $t=\bar d/(s_d/\sqrt{10})$. Rejeitamos a hipótese de diferença média zero quando $|t|>2{,}262$ (teste bilateral, nove graus de liberdade, 5\%). O percentual expressa $100(\bar A-\bar B)/\bar B$.")
    linhas=[]
    for r in testes:
        base = r["READER"]
        a,b=r["COMPARACAO"].split("_x_")
        dif=float(r["MEDIA_DIFERENCAS_MS"])
        ref=encontrar(resumo,base,r["CONFIGURACAO"],b,totais[base],100)
        linhas.append([base, "Simples" if base=="nasa" else "Complexa",nomes[a]+" / "+nomes[b],
                      f'{dif:+.5f}',f'{float(r["DP_DIFERENCAS_MS"]):.5f}',
                      f'{100*dif/float(ref["SEARCH_MS_MEDIA"]):+.1f}',f'{float(r["T_CALCULADO"]):.2f}',
                      f'{2 * distribuicao_t.sf(abs(float(r["T_CALCULADO"])), 9):.4f}',
                      "Sim" if r["REJEITA_H0"]=="1" else "Não"])
    partes.append(tabela(["Base","Busca","A / B",r"$\bar d$ (ms)",r"$s_d$ (ms)",r"$\Delta$ (\%)","$t$","$p$","Rejeita?"],linhas))
    detectados = [f'{r[0].upper()} ({r[2]})' for r in linhas if r[-1]=='Sim']
    decisao = ("Diferenças detectadas a 5\\%: " + ", ".join(detectados) + "."
               if detectados else "Nenhum dos quatro testes rejeitou a hipótese de diferença média zero.")
    significativos = sum(2 * distribuicao_t.sf(abs(float(r["T_CALCULADO"])), 9) < 0.05 / 4 for r in testes)
    partes.append(decisao +
                  " O teste segue o procedimento para observações pareadas do NIST. Foram feitos quatro testes sem ajuste para comparações múltiplas. Com Bonferroni, o limiar passa a 0,05/4 = 0,0125. " + f"Quantidade de testes abaixo desse limiar: {significativos} de quatro. Dez pares dão pouca informação sobre a distribuição das diferenças.")
    partes.append(r"\newpage\section{Discussão e conclusão}")
    partes.append(r"\paragraph{1. Quando a ABB se aproxima das balanceadas?} Com chaves distintas embaralhadas, a ABB costuma crescer em várias direções e sua busca tem custo médio logarítmico. A sequência ordenada de 5.000 chaves mostrou o pior caso: altura 5.000 na ABB e 13 na AVL e na rubro-negra.")
    partes.append(r"\paragraph{2. Qual o custo das rotações e recolorações?} A AVL e a rubro-negra acrescentam esses ajustes à inserção de chaves novas. Quando a chave se repete, basta anexar o offset. As tabelas de construção mostram por que a contagem de rotações sozinha é insuficiente para prever o tempo: o balanceamento também encurta as próximas descidas. Uma busca usa comparações e ponteiros e faz zero rotações e recolorações.")
    def numero(valor, casas):
        return f"{float(valor):.{casas}f}".replace(".", ",")
    simples = encontrar(resumo, "datatran", "SEARCH_SIMPLES", "avl", totais["datatran"], 1000)
    complexa = encontrar(resumo, "datatran", "SEARCH_COMPLEXA", "avl", totais["datatran"], 1000)
    partes.append(r"\paragraph{3. O número de chaves afeta igualmente as duas buscas?} "
                  "As duas fazem uma descida por chave. Na DATATRAN, com a AVL e 1.000 consultas, "
                  f'a busca simples por latitude fez {inteiro(int(float(simples["SEARCH_COMPARISONS_MEDIA"])))} comparações; '
                  f'a complexa por latitude e UF fez {inteiro(int(float(complexa["SEARCH_COMPARISONS_MEDIA"])))}. '
                  "A árvore de estados tem menos chaves distintas, mas entrega listas longas para exportação.")
    encontrados = int(float(complexa["MATCHED_OFFSETS_MEDIA"]))
    unicos = int(float(complexa["OUTPUT_RECORDS_MEDIA"]))
    partes.append(r"\paragraph{4. Quando a leitura domina?} "
                  f'No lote complexo da DATATRAN acima, a leitura por offset levou {numero(complexa["FETCH_MS_MEDIA"],2)} ms '
                  f'de um total de {numero(complexa["TOTAL_MS_MEDIA"],2)} ms. '
                  f'As consultas encontraram {inteiro(encontrados)} posições contando repetições e exportaram {inteiro(unicos)} registros. '
                  f'Gravar diretamente cada ocorrência exigiria {inteiro(encontrados-unicos)} leituras e escritas adicionais. '
                  "Essa diferença é uma contagem de operações evitadas; o tempo dessa alternativa não foi medido.")
    partes.append(r"\paragraph{5. Os resultados se repetem entre bases?} "
                  "As três árvores exportaram os mesmos registros nas dez repetições de cada configuração. "
                  "Os tempos variaram entre repetições, conforme os desvios padrão. Com 100 chaves, "
                  f'{sum(r["READER"]=="nasa" and r["REJEITA_H0"]=="1" for r in testes)} dos dois pares na NASA e '
                  f'{sum(r["READER"]=="datatran" and r["REJEITA_H0"]=="1" for r in testes)} na DATATRAN tiveram diferença detectável. '
                  "A baixa cardinalidade foi avaliada apenas na busca complexa da DATATRAN (coluna UF); as consultas da NASA e as tabelas de construção usam colunas de alta cardinalidade. Essas conclusões valem para as bases e as consultas medidas. Uma diferença pequena na busca pode ter pouco efeito no total quando muitos registros são exportados.")
    partes.append(r"""\section*{Referências}
\begin{itemize}
\item SCC0202. Enunciado do Projeto 2 e notas de aula sobre ABB, rotações AVL e árvores rubro-negras.
\item NIST/SEMATECH. \emph{e-Handbook of Statistical Methods}, seção 7.3.1.1, Analysis of paired observations. \url{https://www.itl.nist.gov/div898/handbook/prc/section3/prc311.htm}
\end{itemize}
\end{document}""")
    os.makedirs("relatorio", exist_ok=True)
    os.makedirs("/tmp/pdfs", exist_ok=True)
    with open("relatorio/relatorio.tex", "w", encoding="utf-8") as arquivo:
        arquivo.write("\n\n".join(partes))
    for _ in range(2):
        subprocess.run(["pdflatex", "-interaction=nonstopmode", "-halt-on-error",
                        "-output-directory=/tmp/pdfs", "relatorio/relatorio.tex"],
                       check=True, stdout=subprocess.DEVNULL)
    shutil.copyfile("/tmp/pdfs/relatorio.pdf", "relatorio/relatorio_trabalho2.pdf")


if __name__ == "__main__":
    fazer_relatorio()
