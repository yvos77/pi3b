"""Protocolo experimental: todos os algoritmos e medições são executados em C."""
import argparse
import csv
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
PRODUCTS = (100, 250, 400, 600)
USERS = (50, 100, 250, 500, 1000, 1500)
THRESHOLDS = (10, 6, 3, 1)
EXACT_LIMITS = {10: 1500, 6: 1500, 3: 250, 1: 100}
CONTROL = ("caso", "algoritmo", "modo", "k", "n_solicitado", "repeticao",
           "aquecimento", "status", "linha_execucao", "log", "motivo")


def command_output(command):
    try:
        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, timeout=10)
        return result.stdout.strip() or result.stderr.strip()
    except (OSError, subprocess.TimeoutExpired) as error:
        return str(error)


def read_rows(path):
    if not path.exists():
        return []
    with path.open(encoding="utf-8", newline="") as source:
        return list(csv.DictReader(source))


def plan():
    for n in PRODUCTS:
        yield f"agm-p{n}", "agm", "produtos", 0, n, ["--produtos", str(n)], True
    for algorithm in ("clique-exata", "clique-gulosa"):
        yield "oficial-exato-10", algorithm, "oficial_exato_10", 10, 0, [], True
    for k in THRESHOLDS:
        for n in USERS:
            for algorithm in ("clique-exata", "clique-gulosa"):
                allowed = algorithm != "clique-exata" or n <= EXACT_LIMITS[k]
                yield f"aux-k{k}-u{n}", algorithm, "auxiliar_limiar", k, n, [
                    "--limiar", str(k), "--usuarios", str(n)], allowed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bin", type=Path, default=ROOT / "bin" / ("pi3b.exe" if os.name == "nt" else "pi3b"))
    parser.add_argument("--saida", type=Path)
    parser.add_argument("--repeticoes", type=int, default=5)
    parser.add_argument("--aquecimento", type=int, default=1)
    parser.add_argument("--limite-segundos", type=float, default=20.0)
    args = parser.parse_args()
    if args.repeticoes < 1 or not 0 <= args.aquecimento < args.repeticoes or args.limite_segundos <= 0:
        parser.error("repetições, aquecimento ou limite de tempo inválidos")
    binary = args.bin.resolve()
    if not binary.is_file():
        parser.error(f"compile primeiro: executável ausente em {binary}")
    run_id = datetime.now(timezone.utc).strftime("execucao_%Y%m%dT%H%M%S_%fZ")
    output = (args.saida or ROOT / "resultados/fase2" / run_id).resolve()
    if output.exists() and any(output.iterdir()):
        parser.error("a pasta de saída deve estar vazia; nenhuma execução anterior será sobrescrita")
    (output / "logs").mkdir(parents=True, exist_ok=True)
    metadata = {
        "data_utc": datetime.now(timezone.utc).isoformat(),
        "plataforma": platform.platform(), "python": sys.version,
        "compilador": command_output([os.environ.get("CC", "gcc"), "--version"]).splitlines()[0],
        "git_commit": command_output(["git", "rev-parse", "HEAD"]),
        "executavel": str(binary), "executavel_sha256": hashlib.sha256(binary.read_bytes()).hexdigest(),
        "dados_sha256": {name: hashlib.sha256((ROOT / "dados" / name).read_bytes()).hexdigest()
                          for name in ("meta.txt", "compras.csv", "produtos.csv", "usuarios.csv")},
        "repeticoes": args.repeticoes, "aquecimento": args.aquecimento,
        "limite_externo_segundos": args.limite_segundos,
        "produtos": PRODUCTS, "usuarios_auxiliares": USERS, "limiares_auxiliares": THRESHOLDS,
        "limites_exata": EXACT_LIMITS,
        "amostragem": "subgrafos induzidos pelos primeiros N IDs; oficial usa apenas IDs elegiveis",
        "tempo": "algoritmo C; leitura excluida; construcao registrada separadamente em tempo_preparo_ms",
        "memoria": "estimativa do grafo de entrada + heap do algoritmo; nao e RSS; exclui leitura, preparo, pilha e alocador",
        "nao_aplicavel_csv": -1,
    }
    (output / "metadados.json").write_text(json.dumps(metadata, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    binary_blocked = None
    timed_out = set()
    failures = 0
    successes = 0
    with (output / "controle.csv").open("w", encoding="utf-8", newline="") as control_file:
        writer = csv.DictWriter(control_file, fieldnames=CONTROL)
        writer.writeheader()
        for case, algorithm, mode, k, requested, options, allowed in plan():
            for repetition in range(1, args.repeticoes + 1):
                label = f"{case}-{algorithm}-r{repetition}"
                log_path = output / "logs" / f"{label}.txt"
                row = dict(caso=case, algoritmo=algorithm, modo=mode, k=k, n_solicitado=requested,
                           repeticao=repetition, aquecimento=int(repetition <= args.aquecimento),
                           status="", linha_execucao="", log="", motivo="")
                if not allowed:
                    row.update(status="nao_executado_protocolo", motivo="acima do limite declarado para busca exata neste K")
                elif binary_blocked:
                    row.update(status="nao_executado_bloqueio", motivo=binary_blocked)
                elif (case, algorithm) in timed_out:
                    row.update(status="nao_executado_apos_timeout", motivo="repeticao anterior excedeu limite externo")
                else:
                    command = [str(binary), str(ROOT / "dados"), "lista", algorithm,
                               *options, "--saida", str(output)]
                    before = len(read_rows(output / "execucoes.csv"))
                    details = {"comando": command}
                    try:
                        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True,
                                                timeout=args.limite_segundos)
                        details.update(codigo=result.returncode, stdout=result.stdout, stderr=result.stderr)
                        after = read_rows(output / "execucoes.csv")
                        if result.returncode != 0 or len(after) != before + 1:
                            row.update(status="erro_execucao", motivo=f"retorno={result.returncode}; novas linhas={len(after)-before}")
                            failures += 1
                        else:
                            measured = after[-1]
                            assert measured["algoritmo"] == algorithm and measured["modo"] == mode
                            row.update(status="concluido", linha_execucao=len(after))
                            successes += 1
                    except subprocess.TimeoutExpired as error:
                        details.update(erro="limite externo de tempo", stdout=str(error.stdout or ""), stderr=str(error.stderr or ""))
                        row.update(status="timeout_externo", motivo=f"limite={args.limite_segundos}s; processo encerrado pelo script")
                        timed_out.add((case, algorithm))
                    except OSError as error:
                        details.update(erro=str(error))
                        binary_blocked = str(error)
                        row.update(status="bloqueado_ou_indisponivel", motivo=str(error))
                    log_path.write_text(json.dumps(details, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
                    row["log"] = log_path.relative_to(output).as_posix()
                writer.writerow(row)
                control_file.flush()
                print(f"{label}: {row['status']}", flush=True)
    charts = subprocess.run([sys.executable, str(ROOT / "resultados/fase2/graficos.py"), "--pasta", str(output)], cwd=ROOT)
    print(f"Execução: {output}\nMedições C concluídas: {successes}; erros: {failures}", flush=True)
    if binary_blocked:
        print(f"Bloqueio registrado, sem alterar segurança: {binary_blocked}", flush=True)
    return 1 if failures or charts.returncode else 0


if __name__ == "__main__":
    raise SystemExit(main())
