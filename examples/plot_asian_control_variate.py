import csv
import matplotlib.pyplot as plt
from collections import defaultdict

INPUT_FILE = "asian_control_variate.csv"

METHODS = [
    "Standard",
    "Antithetic",
    "Control variate",
    "Anti + control",
]

COLORS = {
    "Standard": "tab:blue",
    "Antithetic": "tab:orange",
    "Control variate": "tab:green",
    "Anti + control": "tab:red",
}

data = defaultdict(list)

with open(INPUT_FILE, newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        option = row["option"]
        method = row["method"]

        data[(option, method)].append({
            "simulations": int(row["simulations"]),
            "price": float(row["price"]),
            "standard_error": float(row["standard_error"]),
            "beta": float(row["beta"]),
            "variance_reduction": float(row["variance_reduction"]),
            "elapsed_ms": float(row["elapsed_ms"]),
        })

for option in ["CALL", "PUT"]:

    # 1. Standard error convergence
    plt.figure(figsize=(9, 6))

    for method in METHODS:
        rows = data[(option, method)]
        rows.sort(key=lambda x: x["simulations"])

        simulations = [r["simulations"] for r in rows]
        errors = [r["standard_error"] for r in rows]

        plt.loglog(
            simulations,
            errors,
            marker="o",
            linewidth=2,
            label=method,
            color=COLORS[method],
        )

    plt.xlabel("Number of simulated paths")
    plt.ylabel("Standard error")
    plt.title(f"{option.title()} Asian Option: Standard Error Convergence")
    plt.grid(True, which="both", linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(f"asian_{option.lower()}_cv_standard_error.png", dpi=150)
    plt.close()

    # 2. Variance reduction
    plt.figure(figsize=(9, 6))

    for method in METHODS[1:]:
        rows = data[(option, method)]
        rows.sort(key=lambda x: x["simulations"])

        simulations = [r["simulations"] for r in rows]
        reductions = [r["variance_reduction"] for r in rows]

        plt.plot(
            simulations,
            reductions,
            marker="o",
            linewidth=2,
            label=method,
            color=COLORS[method],
        )

    plt.xlabel("Number of simulated paths")
    plt.ylabel("Variance reduction (%)")
    plt.title(f"{option.title()} Asian Option: Variance Reduction")
    plt.ylim(0, 105)
    plt.grid(True, linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(f"asian_{option.lower()}_cv_variance_reduction.png", dpi=150)
    plt.close()

    # 3. Runtime
    plt.figure(figsize=(9, 6))

    for method in METHODS:
        rows = data[(option, method)]
        rows.sort(key=lambda x: x["simulations"])

        simulations = [r["simulations"] for r in rows]
        times = [r["elapsed_ms"] for r in rows]

        plt.loglog(
            simulations,
            times,
            marker="o",
            linewidth=2,
            label=method,
            color=COLORS[method],
        )

    plt.xlabel("Number of simulated paths")
    plt.ylabel("Runtime (ms)")
    plt.title(f"{option.title()} Asian Option: Computational Cost")
    plt.grid(True, which="both", linestyle="--", alpha=0.5)
    plt.legend()
    plt.tight_layout()
    plt.savefig(f"asian_{option.lower()}_cv_runtime.png", dpi=150)
    plt.close()

print("Generated six Asian control-variate plots.")
