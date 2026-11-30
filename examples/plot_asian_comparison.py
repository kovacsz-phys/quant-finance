import csv
from collections import defaultdict

import matplotlib.pyplot as plt


data = defaultdict(lambda: defaultdict(list))

with open("asian_comparison.csv", newline="") as csvfile:
    reader = csv.DictReader(csvfile)

    for row in reader:
        option = row["option"]
        method = row["method"]

        data[option][method].append({
            "simulations": int(row["simulations"]),
            "price": float(row["arithmetic_price"]),
            "standard_error": float(row["standard_error"]),
            "geometric_price": float(row["geometric_price"]),
            "elapsed_ms": float(row["elapsed_ms"]),
        })


# --------------------------------------------------
# 1. Arithmetic Asian option price convergence
# --------------------------------------------------

for option in ("CALL", "PUT"):
    plt.figure(figsize=(9, 6))

    for method in ("Standard", "Antithetic"):
        results = data[option][method]

        paths = [r["simulations"] for r in results]
        prices = [r["price"] for r in results]

        plt.plot(paths, prices, marker="o", label=method)

    geometric_price = data[option]["Standard"][0]["geometric_price"]

    plt.axhline(
        geometric_price,
        linestyle="--",
        label="Geometric Asian reference"
    )

    plt.xscale("log")
    plt.xlabel("Number of simulated paths")
    plt.ylabel("Option price")
    plt.title(f"{option.title()} Asian Option Price Convergence")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()

    plt.savefig(f"asian_{option.lower()}_convergence.png", dpi=150)


# --------------------------------------------------
# 2. Standard error convergence
# --------------------------------------------------

for option in ("CALL", "PUT"):
    plt.figure(figsize=(9, 6))

    for method in ("Standard", "Antithetic"):
        results = data[option][method]

        paths = [r["simulations"] for r in results]
        errors = [r["standard_error"] for r in results]

        plt.plot(paths, errors, marker="o", label=method)

    plt.xscale("log")
    plt.yscale("log")
    plt.xlabel("Number of simulated paths")
    plt.ylabel("Standard error")
    plt.title(f"{option.title()} Asian Option Standard Error")
    plt.grid(True, which="both")
    plt.legend()
    plt.tight_layout()

    plt.savefig(f"asian_{option.lower()}_standard_error.png", dpi=150)


# --------------------------------------------------
# 3. Execution time
# --------------------------------------------------

for option in ("CALL", "PUT"):
    plt.figure(figsize=(9, 6))

    for method in ("Standard", "Antithetic"):
        results = data[option][method]

        paths = [r["simulations"] for r in results]
        times = [r["elapsed_ms"] for r in results]

        plt.plot(paths, times, marker="o", label=method)

    plt.xlabel("Number of simulated paths")
    plt.ylabel("Execution time (ms)")
    plt.title(f"{option.title()} Asian Option Performance")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()

    plt.savefig(f"asian_{option.lower()}_performance.png", dpi=150)


print("Asian option plots generated successfully.")