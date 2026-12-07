"""Confere a saída do executável com registros e offsets conhecidos."""

import os
import subprocess
import tempfile
from pathlib import Path


def executar(*argumentos, sucesso=True):
    processo = subprocess.run(["./trabalho", *map(str, argumentos)],
                              capture_output=True, text=True)
    if processo.returncode != (0 if sucesso else 1):
        raise AssertionError((argumentos, processo.stdout, processo.stderr))
    return dict(linha.split("=", 1) for linha in processo.stdout.splitlines())


def testar(pasta, arvore):
    dados = pasta / "dados.csv"
    consulta = pasta / "consulta.txt"
    saida = pasta / "resultado.csv"
    cabecalho = b"a,b,c\r\n"
    linhas = [b'"x,""y",,1\r\n', b'x,t,2\r\n', b'x,t,2\r\n',
              b',longo,3' + b'z' * 2048]
    dados.write_bytes(cabecalho + b"".join(linhas))
    comum = ["--reader", "nasa", "--input", dados]

    def indexar(coluna, limite=0):
        return executar("--mode", "index", *comum, "--tree", arvore, "--key",
                        coluna, "--index", pasta / coluna, "--limit", limite)

    def buscar(colunas, texto, sucesso=True):
        consulta.write_text(texto)
        indices = []
        for coluna in colunas:
            indices.extend(["--index", pasta / coluna])
        metricas = executar("--mode", "search", *comum, *indices, "--query",
                        consulta, "--output", saida, sucesso=sucesso)
        if sucesso:
            validacao = float(metricas["VALIDATE_CSV_MS"])
            restauracao = float(metricas["RESTORE_INDEX_MS"])
            assert validacao >= 0 and restauracao >= 0
            assert restauracao == float(metricas["LOAD_INDEX_MS"])
        return metricas

    for coluna in "abc":
        indexar(coluna)
    buscar("abc", 'KEY|a|x,"y\nKEY|b|t\nKEY|c|2\nKEY|a|\nKEY|a|x\n')
    assert saida.read_bytes() == dados.read_bytes()
    for texto in ("", "KEY|a|ausente\n"):
        buscar("a", texto)
        assert saida.read_bytes() == cabecalho
    buscar("b", "KEY|b|\n")
    assert saida.read_bytes() == cabecalho + linhas[0]
    indexar("a", 2)
    metricas = buscar("a", "\nKEY|a|x\n \t\r\nKEY|a|x\n")
    assert metricas["MATCHED_OFFSETS"] == "2" and metricas["QUERY_KEYS"] == "2"
    assert saida.read_bytes() == cabecalho + linhas[1]
    buscar("aa", "KEY|a|x\n", sucesso=False)
    buscar("b", "KEY|a|x\n", sucesso=False)
    dados.write_bytes(dados.read_bytes().replace(b"zzz", b"yyy", 1))
    buscar("a", "KEY|a|x\n", sucesso=False)
    dados.write_bytes(cabecalho)
    indexar("a")
    buscar("a", "KEY|a|x\n")
    assert saida.read_bytes() == cabecalho

    dados.write_bytes(cabecalho + b"".join(f"{i:05},igual,x\n".encode()
                                            for i in range(5000)))
    metricas = indexar("a")
    assert int(metricas["TREE_HEIGHT"]) == (5000 if arvore == "abb" else 13)
    indexar("b")
    buscar("b", "KEY|b|igual\n" * 1000)
    assert saida.read_bytes() == dados.read_bytes()
    # As pontas detectam alterações mesmo quando a data é restaurada.
    original = b"a,b,c\n" + b"x,igual,1\n" * 20000
    dados.write_bytes(original)
    indexar("b")
    instante = dados.stat().st_mtime_ns
    for posicao in (12, len(original) - 3):
        alterado = bytearray(original)
        alterado[posicao] ^= 1
        dados.write_bytes(alterado)
        os.utime(dados, ns=(instante, instante))
        buscar("b", "KEY|b|igual\n", sucesso=False)
    dados.write_bytes(original)
    os.utime(dados, ns=(instante + 10**9,) * 2)
    buscar("b", "KEY|b|igual\n")
    assert saida.read_bytes() == original
    indexar("a")
    indice = pasta / "a"
    conteudo = indice.read_bytes()
    indice.write_bytes(b"TRB2IDX" + conteudo[7:])
    buscar("a", "KEY|a|x\n", sucesso=False)
    indice.write_bytes(conteudo[:-5])
    buscar("a", "KEY|a|x\n", sucesso=False)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as pasta:
        for arvore in ("abb", "avl", "rubro_negra"):
            testar(Path(pasta), arvore)
            print(arvore, "OK")
