"""Compila testes separados, executa os possíveis e registra bloqueios do sistema."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
TESTS = ("grafo_ponderado", "projecao", "agm", "similaridade", "clique")
FLAGS = ("-std=c11", "-Wall", "-Wextra", "-Werror", "-pedantic", "-O2", "-Isrc")


def protected_hashes():
    return {path.relative_to(ROOT).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest()
            for folder in ("dados", "artigo", "resultados") for path in (ROOT / folder).rglob("*")
            if path.is_file() and "fase2" not in path.relative_to(ROOT).parts}


def run(command, timeout=120):
    try:
        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=timeout)
        status = "passou" if result.returncode == 0 else "bloqueado" if result.returncode == 77 else "erro"
        return dict(comando=list(map(str, command)), status=status, codigo=result.returncode,
                    stdout=result.stdout, stderr=result.stderr)
    except OSError as error:
        return dict(comando=list(map(str, command)), status="bloqueado_ou_indisponivel", erro=str(error))
    except subprocess.TimeoutExpired as error:
        return dict(comando=list(map(str, command)), status="timeout", erro=str(error))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--saida", type=Path)
    args = parser.parse_args()
    name = datetime.now(timezone.utc).strftime("validacao_%Y%m%dT%H%M%S_%fZ")
    output = (args.saida or ROOT / "resultados/fase2" / name).resolve()
    if output.exists() and any(output.iterdir()):
        parser.error("a pasta de saída precisa estar vazia")
    output.mkdir(parents=True, exist_ok=True)
    (ROOT / "bin").mkdir(exist_ok=True)
    before = protected_hashes()
    compiler = os.environ.get("CC", "gcc")
    sources = [str(path.relative_to(ROOT)) for path in sorted((ROOT / "src").glob("*.c")) if path.name != "main.c"]
    suffix = ".exe" if os.name == "nt" else ""
    report = dict(plataforma=platform.platform(), data_utc=datetime.now(timezone.utc).isoformat(),
                  testes=[], analise_estatica=[], valgrind=[])
    valgrind = shutil.which("valgrind")
    for name in TESTS:
        executable = ROOT / "bin" / f"teste_{name}{suffix}"
        compilation = run([compiler, *FLAGS, f"tests/teste_{name}.c", *sources, "-o", str(executable)])
        item = dict(teste=name, compilacao=compilation)
        if compilation["status"] == "passou":
            execution = run([str(executable)])
            item["execucao"] = execution
            print(f"teste_{name}: {execution['status']}", flush=True)
            if valgrind and os.name != "nt" and execution["status"] == "passou":
                check = run([valgrind, "--leak-check=full", "--show-leak-kinds=all", "--error-exitcode=99", str(executable)])
                report["valgrind"].append(dict(teste=name, **check))
        else:
            print(f"teste_{name}: compilação {compilation['status']}", flush=True)
        report["testes"].append(item)
    cli = run([sys.executable, "tests/teste_cli.py"])
    report["cli"] = cli
    print(f"teste_cli: {cli['status']}", flush=True)
    for name in ("grafo_ponderado", "projecao", "agm", "similaridade", "clique", "fase2"):
        check = run([compiler, *FLAGS, "-fanalyzer", "-c", f"src/{name}.c", "-o", f"bin/analise_{name}.o"])
        report["analise_estatica"].append(dict(modulo=name, **check))
        print(f"análise {name}: {check['status']}", flush=True)
    report["valgrind_disponivel"] = bool(valgrind and os.name != "nt")
    after = protected_hashes()
    report["arquivos_protegidos_alterados"] = [name for name in before.keys() | after.keys() if before.get(name) != after.get(name)]
    (output / "relatorio.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    for item in report["testes"]:
        (output / f"teste_{item['teste']}.txt").write_text(json.dumps(item, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(f"Relatório: {output / 'relatorio.json'}", flush=True)
    errors = [item["compilacao"]["status"] for item in report["testes"]]
    errors += [item.get("execucao", {}).get("status", "") for item in report["testes"]]
    errors += [cli["status"]] + [item["status"] for item in report["analise_estatica"] + report["valgrind"]]
    return 1 if any(status in ("erro", "timeout") for status in errors) or report["arquivos_protegidos_alterados"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
