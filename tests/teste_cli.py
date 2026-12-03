"""Integracao do executavel C; usa somente diretorios temporarios para resultados."""
import argparse
import csv
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def executar(binary, cwd, dataset, command, *options, expected=0):
    result = subprocess.run(
        [str(binary), str(dataset), "lista", command, *map(str, options)],
        cwd=cwd, capture_output=True, text=True, timeout=30,
    )
    assert result.returncode == expected, (command, options, result.stdout, result.stderr)
    return result.stdout


def linhas(path):
    with path.open(encoding="utf-8", newline="") as source:
        return list(csv.DictReader(source))


def validar_clique(row, baskets, eligible_prefix=None):
    members = list(map(int, row["vertices_originais"].split()))
    assert len(members) == int(row["clique"]) == len(set(members))
    for u in members:
        if row["modo"] == "oficial_exato_10":
            assert len(baskets[u]) == 10
        if eligible_prefix is not None:
            assert u in eligible_prefix
    for i, u in enumerate(members):
        for v in members[i + 1:]:
            if row["modo"] == "oficial_exato_10":
                assert baskets[u] == baskets[v]
            else:
                assert len(baskets[u] & baskets[v]) >= int(row["k"])


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bin", type=Path, default=ROOT / "bin" / ("pi3b.exe" if os.name == "nt" else "pi3b"))
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    binary = args.bin.resolve()
    baskets = [set() for _ in range(1500)]
    for row in linhas(ROOT / "dados/compras.csv"):
        baskets[int(row["usuario"])].add(int(row["produto"]))

    with tempfile.TemporaryDirectory(prefix="pi3b-cli-") as temporary:
        cwd = Path(temporary)
        (cwd / "resultados").mkdir()
        sample = ROOT / "dados/amostras/n100"
        outputs = {}
        for command in ("resumo", "bipartido", "componentes", "nicho", "visualizar"):
            outputs[command] = executar(binary, cwd, sample, command)
        assert "vertices: 106" in outputs["resumo"]
        assert "GRAFO BIPARTIDO" in outputs["bipartido"]
        assert "componentes conexos:" in outputs["componentes"]
        assert len(linhas(cwd / "resultados/saltos.csv")) == 106
        assert "graph compras" in (cwd / "resultados/grafo.dot").read_text()
        assert len(linhas(cwd / "resultados/tempos.csv")) == 4

        if args.baseline:
            reference = cwd / "referencia"
            (reference / "resultados").mkdir(parents=True)
            for command, actual in outputs.items():
                before = executar(args.baseline.resolve(), reference, sample, command)
                normalize = lambda text: re.sub(r"tempo: [0-9.]+ ms", "tempo: <variavel> ms", text)
                assert normalize(before) == normalize(actual), command
            assert (reference / "resultados/saltos.csv").read_bytes() == (cwd / "resultados/saltos.csv").read_bytes()

        output = cwd / "fase2"

        def phase2(dataset, command, *options):
            executar(binary, cwd, dataset, command, *options, "--saida", output)
            row = linhas(output / "execucoes.csv")[-1]
            assert row["algoritmo"] == command
            assert float(row["tempo_ms"]) >= 0 and int(row["memoria_bytes"]) > 0
            return row

        projection = phase2(sample, "projecao")
        assert projection["v"] == "60" and projection["modo"] == "produtos"
        agm = phase2(ROOT / "dados", "agm")
        assert [int(agm[key]) for key in ("v", "e", "componentes", "arestas_agm", "peso_total")] == [600, 20781, 1, 599, 5391]
        limited = phase2(ROOT / "dados", "agm", "--produtos", 100)
        assert int(limited["v"]) == 100
        assert int(limited["arestas_agm"]) == 100 - int(limited["componentes"])
        official = phase2(ROOT / "dados", "clique-exata")
        assert [int(official[key]) for key in ("v", "e", "clique")] == [135, 0, 1]
        assert official["modo"] == "oficial_exato_10"
        validar_clique(official, baskets)
        for algorithm in ("clique-exata", "clique-gulosa"):
            auxiliary = phase2(ROOT / "dados", algorithm, "--limiar", 10)
            assert auxiliary["modo"] == "auxiliar_limiar"
            assert int(auxiliary["v"]) == 1500 and int(auxiliary["e"]) == 23
            assert 1 <= int(auxiliary["clique"]) <= 4
            if algorithm == "clique-exata":
                assert int(auxiliary["clique"]) == 4
            validar_clique(auxiliary, baskets)
        prefix = phase2(ROOT / "dados", "clique-gulosa", "--usuarios", 20)
        eligible = [u for u, items in enumerate(baskets) if len(items) == 10]
        assert int(prefix["v"]) == 20
        validar_clique(prefix, baskets, eligible[:20])
        auxiliary = phase2(ROOT / "dados", "clique-exata", "--limiar", 10, "--usuarios", 100)
        assert int(auxiliary["v"]) == 100
        assert all(int(v) < 100 for v in auxiliary["vertices_originais"].split())

        before = len(linhas(output / "execucoes.csv"))
        for command, options in (
            ("agm", ("--produtos", "601")), ("agm", ("--limiar", "10")),
            ("agm", ("--produtos", "1.5")), ("clique-exata", ("--limiar", "0")),
            ("clique-exata", ("--limiar", "-1")), ("clique-exata", ("--limiar",)),
            ("clique-exata", ("--usuarios", "136")), ("clique-gulosa", ("--desconhecida", "1")),
        ):
            executar(binary, cwd, ROOT / "dados", command, *options, "--saida", output, expected=1)
        assert len(linhas(output / "execucoes.csv")) == before
        assert len(linhas(output / "tempos.csv")) == before
    print("CLI: comandos da Fase I preservados; Fase II, IDs originais, limites e erros passaram.")


if __name__ == "__main__":
    try:
        main()
    except OSError as exc:
        print(f"Execucao indisponivel/bloqueada pelo sistema: {exc}")
        raise SystemExit(77)
