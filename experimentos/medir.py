"""Gera amostras fixas, executa o protocolo e resume as métricas do trabalho."""

import csv
import hashlib
import json
import os
import platform
import random
import statistics
import subprocess
import sys

SEMENTE = 2026
REPETICOES = 10
TAMANHOS = (1000, 10000, 0)
ARVORES = ("abb", "avl", "rubro_negra")
CONSULTAS_SIMPLES = (1, 10, 100, 1000)
CONSULTAS_COMPLEXAS = (10, 100, 1000)
BASES = {
    "nasa": ("asteroids.csv", ",", "asteroid_designation",
             "asteroid_fullname"),
    "datatran": ("datatran2026.csv", ";", "latitude", "uf"),
}


def ler_metricas(texto):
    metricas = {}
    for linha in texto.splitlines():
        if "=" in linha:
            nome, valor = linha.split("=", 1)
            metricas[nome] = valor
    if metricas.get("STATUS") != "OK":
        raise RuntimeError("O programa informou falha: " + texto)
    return metricas


def gerar_amostras(leitor, origem, delimitador):
    codificacao = "latin-1" if leitor == "datatran" else "utf-8-sig"
    codificacao_saida = "latin-1" if leitor == "datatran" else "utf-8"
    saidas = {}
    with open(origem, "rb") as arquivo:
        cabecalho = next(csv.reader([arquivo.readline().decode(codificacao)],
                                    delimiter=delimitador))
        posicoes = []
        while True:
            offset = arquivo.tell()
            if not arquivo.readline():
                break
            posicoes.append(offset)
        for tamanho in TAMANHOS:
            rng = random.Random(SEMENTE + tamanho + len(leitor))
            ordem = posicoes.copy()
            rng.shuffle(ordem)
            selecionadas = ordem[:tamanho] if tamanho else ordem
            nome = "experimentos/dados/{}_{}.csv".format(
                leitor, tamanho or "completa")
            chaves = []
            colunas = BASES[leitor][2:]
            with open(nome, "w", newline="", encoding=codificacao_saida) as saida:
                gravador = csv.writer(saida, delimiter=delimitador, lineterminator="\n")
                gravador.writerow(cabecalho)
                for offset in selecionadas:
                    arquivo.seek(offset)
                    linha = arquivo.readline().decode(codificacao_saida)
                    campos = next(csv.reader([linha], delimiter=delimitador))
                    gravador.writerow(campos)
                    chaves.append({c: campos[cabecalho.index(c)] for c in colunas})
            saidas[tamanho] = (nome, chaves)
    return saidas


def consultas_simples(registros, coluna, quantidade, nome, leitor, rng):
    valores = [registro[coluna] for registro in registros]
    linhas = []
    chaves = []
    for indice in range(quantidade):
        if indice > 0 and indice % 17 == 0:
            valor = chaves[-1]
        elif indice % 10 == 7:
            valor = "__inexistente_{}_{}".format(leitor, indice)
        else:
            valor = rng.choice(valores)
        chaves.append(valor)
        linhas.append("KEY|{}|{}\n".format(coluna, valor))
    with open(nome, "w", encoding="utf-8", newline="") as arquivo:
        arquivo.writelines(linhas)


def consultas_complexas(registros, coluna_a, coluna_b, quantidade,
                        nome, leitor, rng):
    valores_a = [registro[coluna_a] for registro in registros]
    valores_b = [registro[coluna_b] for registro in registros]
    linhas = []
    chaves = []
    for indice in range(quantidade):
        coluna = coluna_a if indice % 2 == 0 else coluna_b
        if indice > 1 and indice % 17 == 0:
            valor = chaves[-2]
        elif indice % 10 == 7:
            valor = "__inexistente_{}_{}".format(leitor, indice)
        elif coluna == coluna_a:
            valor = rng.choice(valores_a)
        else:
            valor = rng.choice(valores_b)
        chaves.append(valor)
        linhas.append("KEY|{}|{}\n".format(coluna, valor))
    with open(nome, "w", encoding="utf-8", newline="") as arquivo:
        arquivo.writelines(linhas)


def executar(argumentos):
    resultado = subprocess.run(argumentos, check=True, text=True,
                               capture_output=True)
    return ler_metricas(resultado.stdout)


def salvar_csv(nome, linhas):
    if not linhas:
        return
    campos = []
    for linha in linhas:
        for campo in linha:
            if campo not in campos:
                campos.append(campo)
    with open(nome, "w", newline="", encoding="utf-8") as arquivo:
        escritor = csv.DictWriter(arquivo, fieldnames=campos)
        escritor.writeheader()
        escritor.writerows(linhas)


def executar_experimentos():
    os.makedirs("experimentos/dados", exist_ok=True)
    os.makedirs("experimentos/consultas", exist_ok=True)
    os.makedirs("experimentos/indices", exist_ok=True)
    os.makedirs("experimentos/resultados", exist_ok=True)
    linhas_brutas = []
    validacoes = []

    for leitor, configuracao in BASES.items():
        arquivo_base, delimitador, chave_a, chave_b = configuracao
        amostras = gerar_amostras(
            leitor, os.path.join("dados", arquivo_base), delimitador)
        for tamanho, (entrada, registros) in amostras.items():
            rotulo_tamanho = "completa" if tamanho == 0 else str(tamanho)
            pasta_consulta = os.path.join(
                "experimentos/consultas", leitor, rotulo_tamanho)
            os.makedirs(pasta_consulta, exist_ok=True)
            rng = random.Random(SEMENTE + tamanho + len(leitor) * 13)
            for quantidade in CONSULTAS_SIMPLES:
                consultas_simples(
                    registros, chave_a, quantidade,
                    os.path.join(pasta_consulta,
                                 "simples_{}.txt".format(quantidade)),
                    leitor, rng)
            for quantidade in CONSULTAS_COMPLEXAS:
                consultas_complexas(
                    registros, chave_a, chave_b, quantidade,
                    os.path.join(pasta_consulta,
                                 "complexa_{}.txt".format(quantidade)),
                    leitor, rng)

            for repeticao in range(REPETICOES):
                inicio = (repeticao + TAMANHOS.index(tamanho) +
                          list(BASES).index(leitor)) % len(ARVORES)
                ordem = ARVORES[inicio:] + ARVORES[:inicio]
                hashes = {}
                for arvore in ordem:
                    nome_a = "experimentos/indices/{}_{}_{}_{}_a.idx".format(
                        leitor, rotulo_tamanho, repeticao, arvore)
                    nome_b = "experimentos/indices/{}_{}_{}_{}_b.idx".format(
                        leitor, rotulo_tamanho, repeticao, arvore)
                    metricas = executar([
                        "./trabalho", "--mode", "index", "--reader", leitor,
                        "--input", entrada, "--tree", arvore, "--key", chave_a,
                        "--index", nome_a, "--limit", "0"])
                    linhas_brutas.append({
                        "ETAPA": "BUILD", "READER": leitor,
                        "TAMANHO": len(registros), "TREE": arvore,
                        "REPETICAO": repeticao + 1, "CONSULTAS": 0,
                        "COLUNA": chave_a, **metricas})
                    metricas_b = executar([
                        "./trabalho", "--mode", "index", "--reader", leitor,
                        "--input", entrada, "--tree", arvore, "--key", chave_b,
                        "--index", nome_b, "--limit", "0"])
                    linhas_brutas.append({
                        "ETAPA": "BUILD", "READER": leitor,
                        "TAMANHO": len(registros), "TREE": arvore,
                        "REPETICAO": repeticao + 1, "CONSULTAS": 0,
                        "COLUNA": chave_b, **metricas_b})

                    pasta_consulta = os.path.join(
                        "experimentos/consultas", leitor, rotulo_tamanho)
                    tipos_consulta = [
                        ("simples", chave_a, CONSULTAS_SIMPLES, [nome_a]),
                        ("complexa", chave_a, CONSULTAS_COMPLEXAS, [nome_a, nome_b]),
                    ]
                    for tipo, coluna, contagens, lista_indices in tipos_consulta:
                        for quantidade in contagens:
                            consulta = os.path.join(
                                pasta_consulta,
                                "{}_{}.txt".format(tipo, quantidade))
                            saida = os.path.join(
                                "experimentos/resultados",
                                "{}_{}_{}_{}_{}_{}.csv".format(
                                    leitor, rotulo_tamanho, repeticao, arvore,
                                    tipo, quantidade))
                            metricas_busca = executar([
                                "./trabalho", "--mode", "search", "--reader",
                                leitor, "--input", entrada,
                                *[argumento for arquivo in lista_indices
                                  for argumento in ("--index", arquivo)],
                                "--query", consulta, "--output", saida])
                            linhas_brutas.append({
                                "ETAPA": "SEARCH_" + tipo.upper(),
                                "READER": leitor, "TAMANHO": len(registros),
                                "TREE": arvore, "REPETICAO": repeticao + 1,
                                "CONSULTAS": quantidade, "COLUNA": coluna,
                                **metricas_busca})
                            with open(saida, "rb") as arquivo:
                                digest = hashlib.sha256(arquivo.read()).hexdigest()
                            chave_validacao = (leitor, rotulo_tamanho,
                                               repeticao, tipo, quantidade)
                            if chave_validacao in hashes:
                                igual = hashes[chave_validacao] == digest
                            else:
                                hashes[chave_validacao] = digest
                                igual = True
                            validacoes.append({
                                "READER": leitor, "TAMANHO": len(registros),
                                "REPETICAO": repeticao + 1, "ETAPA": tipo,
                                "CONSULTAS": quantidade, "TREE": arvore,
                                "SAIDAS_IGUAIS": int(igual)})
                            os.remove(saida)
                    os.remove(nome_a)
                    os.remove(nome_b)
                print("Concluído: {} / {} / repetição {}".format(
                    leitor, rotulo_tamanho, repeticao + 1), flush=True)

    salvar_csv("experimentos/medicoes.csv", linhas_brutas)
    salvar_csv("experimentos/validacao.csv", validacoes)
    gerar_resumos(linhas_brutas)
    salvar_ambiente()


def gerar_resumos(linhas):
    grupos = {}
    for linha in linhas:
        colunas = ("READER", "TAMANHO", "TREE", "ETAPA", "CONSULTAS",
                   "COLUNA")
        chave = tuple(linha.get(coluna, "") for coluna in colunas)
        grupos.setdefault(chave, []).append(linha)
    resumo = []
    metricas = ("BUILD_MS", "SAVE_INDEX_MS", "INSERT_COMPARISONS",
                "TREE_HEIGHT", "ROTATIONS", "RECOLORS", "SEARCH_MS",
                "SEARCH_COMPARISONS", "LOAD_INDEX_MS", "VALIDATE_CSV_MS", "RESTORE_INDEX_MS", "FETCH_MS",
                "WRITE_MS", "TOTAL_MS", "MATCHED_OFFSETS", "OUTPUT_RECORDS")
    for chave, repeticoes in grupos.items():
        item = dict(zip(("READER", "TAMANHO", "TREE", "ETAPA",
                         "CONSULTAS", "COLUNA"), chave))
        for metrica in metricas:
            valores = [float(repeticao[metrica]) for repeticao in repeticoes
                       if metrica in repeticao]
            if valores:
                item[metrica + "_MEDIA"] = statistics.mean(valores)
                item[metrica + "_DP"] = (statistics.stdev(valores)
                                           if len(valores) > 1 else 0.0)
        resumo.append(item)
    referencias = {(r["READER"], r["TAMANHO"], r["ETAPA"], r["CONSULTAS"], r["COLUNA"]): r
                   for r in resumo if r["TREE"] == "abb"}
    for r in resumo:
        chave = (r["READER"], r["TAMANHO"], r["ETAPA"], r["CONSULTAS"], r["COLUNA"])
        metrica = "BUILD_MS_MEDIA" if r["ETAPA"] == "BUILD" else "SEARCH_MS_MEDIA"
        base = referencias[chave][metrica]
        r["DIF_PERCENTUAL_REF_ABB"] = 100 * (r[metrica] - base) / base if base else ""
    salvar_csv("experimentos/resumo.csv", resumo)
    gerar_testes_pareados(linhas)


def gerar_testes_pareados(linhas):
    configuracoes = (("nasa", "SEARCH_SIMPLES", 100),
                     ("datatran", "SEARCH_COMPLEXA", 100))
    comparacoes = (("abb", "avl"), ("avl", "rubro_negra"))
    resultados = []

    for leitor, etapa, quantidade in configuracoes:
        por_arvore = {}
        tamanho_completo = max(int(linha["TAMANHO"]) for linha in linhas
                               if linha["READER"] == leitor)
        for linha in linhas:
            if (linha["READER"] == leitor and
                    int(linha["TAMANHO"]) == tamanho_completo and
                    linha["ETAPA"] == etapa and
                    int(linha["CONSULTAS"]) == quantidade):
                por_arvore.setdefault(linha["TREE"], {})[
                    int(linha["REPETICAO"])] = float(linha["SEARCH_MS"])
        for primeira, segunda in comparacoes:
            diferencas = [por_arvore[primeira][repeticao] -
                          por_arvore[segunda][repeticao]
                          for repeticao in range(1, REPETICOES + 1)]
            media = statistics.mean(diferencas)
            desvio = statistics.stdev(diferencas)
            estatistica_t = (media / (desvio / (REPETICOES ** 0.5))
                             if desvio != 0 else 0.0)
            resultados.append({
                "READER": leitor,
                "CONFIGURACAO": etapa,
                "CONSULTAS": quantidade,
                "COMPARACAO": primeira + "_x_" + segunda,
                "REPETICOES_PAREADAS": REPETICOES,
                "MEDIA_DIFERENCAS_MS": media,
                "DP_DIFERENCAS_MS": desvio,
                "T_CALCULADO": estatistica_t,
                "T_CRITICO_DF9_5PCT": 2.262,
                "REJEITA_H0": int(abs(estatistica_t) > 2.262),
            })
    salvar_csv("experimentos/teste_t_pareado.csv", resultados)


def salvar_ambiente():
    ambiente = {
        "sistema": platform.platform(),
        "maquina": platform.machine(),
        "processador": next((linha.split(":", 1)[1].strip() for linha in
                            open("/proc/cpuinfo") if linha.startswith("model name")),
                           platform.machine()),
        "python": sys.version,
        "compilador": subprocess.run(
            ["cc", "--version"], check=True, text=True,
            capture_output=True).stdout.splitlines()[0],
        "opcoes_compilacao": "-D_FILE_OFFSET_BITS=64 -D_POSIX_C_SOURCE=200809L -std=c99 -Wall -Wextra -Wpedantic -O2",
        "semente": SEMENTE,
        "repeticoes": REPETICOES,
        "tamanhos": list(TAMANHOS),
        "observacao": "Linhas amostradas e embaralhadas com semente fixa.",
    }
    with open("experimentos/ambiente.json", "w", encoding="utf-8") as arquivo:
        json.dump(ambiente, arquivo, ensure_ascii=False, indent=2)


if __name__ == "__main__":
    executar_experimentos()
