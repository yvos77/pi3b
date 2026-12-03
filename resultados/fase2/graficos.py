"""Gráficos a partir de medições C concluídas, descartando o aquecimento."""
import argparse
import csv
from collections import defaultdict
from pathlib import Path
import statistics

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MaxNLocator


def rows(path):
    if not path.exists():
        return []
    with path.open(encoding="utf-8", newline="") as source:
        return list(csv.DictReader(source))


def summarize(folder):
    measurements = rows(folder / "execucoes.csv")
    groups = defaultdict(list)
    for control in rows(folder / "controle.csv"):
        if control["status"] != "concluido" or control["aquecimento"] != "0":
            continue
        measurement = measurements[int(control["linha_execucao"]) - 1]
        key = (measurement["algoritmo"], measurement["modo"], int(measurement["k"]), int(measurement["v"]))
        groups[key].append(measurement)
    result = []
    for (algorithm, mode, k, n), items in sorted(groups.items()):
        times = [float(item["tempo_ms"]) for item in items]
        first = items[0]
        for field in ("e", "memoria_bytes", "componentes", "arestas_agm", "peso_total", "clique", "estados"):
            assert len({item[field] for item in items}) == 1, (algorithm, mode, k, n, field)
        result.append(dict(algoritmo=algorithm, modo=mode, k=k, v=n, e=int(first["e"]),
                           medicoes=len(items), media_ms=statistics.mean(times),
                           desvio_ms=statistics.stdev(times) if len(times) > 1 else 0.0,
                           memoria_bytes=int(first["memoria_bytes"]), clique=int(first["clique"]),
                           estados=int(first["estados"]), componentes=int(first["componentes"]),
                           arestas_agm=int(first["arestas_agm"]), peso_total=int(first["peso_total"])))
    fields = ("algoritmo", "modo", "k", "v", "e", "medicoes", "media_ms", "desvio_ms", "memoria_bytes",
              "clique", "estados", "componentes", "arestas_agm", "peso_total")
    with (folder / "resumo.csv").open("w", encoding="utf-8", newline="") as target:
        writer = csv.DictWriter(target, fieldnames=fields)
        writer.writeheader()
        writer.writerows(result)
    return result


def plot_lines(ax, data, metric, algorithms, title, ylabel):
    for algorithm, label in algorithms:
        points = sorted((row for row in data if row["algoritmo"] == algorithm), key=lambda row: row["v"])
        if points:
            values = [row[metric] / 1024 if metric == "memoria_bytes" else row[metric] for row in points]
            style = dict(marker="x" if algorithm == "clique-gulosa" else "o",
                         linestyle="--" if algorithm == "clique-gulosa" else "-", markersize=6)
            if algorithm == "clique-exata":
                style["markerfacecolor"] = "none"
            if metric == "media_ms":
                ax.errorbar([row["v"] for row in points], values,
                            yerr=[row["desvio_ms"] for row in points], capsize=3, label=label, **style)
            else:
                ax.plot([row["v"] for row in points], values, label=label, **style)
    ax.set_title(title)
    ax.set_xlabel("Vértices do subgrafo induzido")
    ax.set_ylabel(ylabel)
    ax.grid(alpha=0.25)
    if ax.lines:
        ax.legend()
    else:
        ax.text(0.5, 0.5, "Sem medições C concluídas\nconsulte controle.csv", ha="center", va="center", transform=ax.transAxes)
    if metric == "clique":
        ax.set_ylim(bottom=0)
        ax.yaxis.set_major_locator(MaxNLocator(integer=True))


def comparison(folder, data, metric, filename, ylabel):
    fig, axes = plt.subplots(2, 3, figsize=(15, 8), constrained_layout=True)
    panels = [("oficial_exato_10", 10, "Oficial: cestas idênticas de dez produtos")]
    panels += [("auxiliar_limiar", k, f"Auxiliar: limiar K={k}") for k in (10, 6, 3, 1)]
    for ax, (mode, k, title) in zip(axes.flat, panels):
        subset = [row for row in data if row["modo"] == mode and row["k"] == k]
        plot_lines(ax, subset, metric, (("clique-exata", "Exata"), ("clique-gulosa", "Gulosa")), title, ylabel)
        if metric == "media_ms":
            ax.set_yscale("symlog", linthresh=0.001)
    axes.flat[-1].axis("off")
    note = "Exata: limites de tamanho declarados\ne limite externo de tempo.\nAusência de ponto não significa zero.\n\n"
    if metric == "media_ms":
        note += "Tempo: escala symlog; região linear\naté 0,001 ms. Barras: desvio-padrão."
    elif metric == "clique":
        note += "A gulosa sempre retorna clique válida;\nnão há garantia de optimalidade."
    else:
        note += "Memória: heap estimado + grafo.\nNão representa RSS nem inclui preparo."
    axes.flat[-1].text(0, 0.9, note, va="top", fontsize=10)
    fig.savefig(folder / filename, dpi=180)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pasta", type=Path, required=True)
    args = parser.parse_args()
    data = summarize(args.pasta)
    fig, ax = plt.subplots(figsize=(8, 5), constrained_layout=True)
    plot_lines(ax, data, "media_ms", (("agm", "Prim máximo"),), "Tempo da AGM por tamanho", "Tempo do algoritmo (ms)")
    fig.savefig(args.pasta / "tempo_agm.png", dpi=180)
    plt.close(fig)
    comparison(args.pasta, data, "media_ms", "tempo_clique.png", "Tempo do algoritmo (ms, symlog)")
    comparison(args.pasta, data, "clique", "tamanho_clique.png", "Tamanho da clique válida")
    comparison(args.pasta, data, "memoria_bytes", "memoria_clique.png", "Heap estimado + grafo (KiB)")
    fig, ax = plt.subplots(figsize=(8, 5), constrained_layout=True)
    plot_lines(ax, data, "memoria_bytes", (("agm", "Prim máximo"),), "Memória da AGM por tamanho", "Heap estimado + grafo (KiB)")
    fig.savefig(args.pasta / "memoria_agm.png", dpi=180)
    plt.close(fig)
    print(f"Resumo e cinco gráficos salvos em {args.pasta}")


if __name__ == "__main__":
    main()
