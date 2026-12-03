import csv
import matplotlib.pyplot as plt
import numpy as np

schemes = ["ExplicitEuler", "ImplicitEuler", "CrankNicolson"]
labels = ["Explicit Euler", "Implicit Euler", "Crank–Nicolson"]

data = {scheme: [] for scheme in schemes}

with open("american_finite_difference.csv", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        data[row["scheme"]].append({
            "grid": int(row["log_price_steps"]),
            "call_price": float(row["call_price"]),
            "call_error": float(row["call_error"]),
            "put_price": float(row["put_price"]),
            "put_error": float(row["put_error"]),
        })

reference_prices = {
    "call": 10.44958378,
    "put": 6.08998995,
}

for option in ["call", "put"]:
    # Price convergence
    plt.figure(figsize=(8, 5))

    for scheme, label in zip(schemes, labels):
        rows = sorted(data[scheme], key=lambda row: row["grid"])
        grids = [row["grid"] for row in rows]
        prices = [row[f"{option}_price"] for row in rows]

        plt.plot(grids, prices, marker="o", label=label)

    plt.axhline(
        reference_prices[option],
        linestyle="--",
        label="2000-step CRR reference"
    )

    plt.xlabel("Log-price grid intervals")
    plt.ylabel("Option price")
    plt.title(f"American {option.capitalize()} Price Convergence")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()

    plt.savefig(
        f"american_finite_difference_{option}_convergence.png",
        dpi=300
    )

    # Absolute error convergence
    plt.figure(figsize=(8, 5))

    for scheme, label in zip(schemes, labels):
        rows = sorted(data[scheme], key=lambda row: row["grid"])
        grids = [row["grid"] for row in rows]
        errors = [row[f"{option}_error"] for row in rows]

        plt.loglog(grids, errors, marker="o", label=label)

    plt.xlabel("Log-price grid intervals")
    plt.ylabel("Absolute pricing error")
    plt.title(f"American {option.capitalize()} Pricing Error")
    plt.grid(True, which="both")
    plt.legend()
    plt.tight_layout()

    plt.savefig(
        f"american_finite_difference_{option}_error.png",
        dpi=300
    )

plt.show()

print("American finite-difference convergence plots generated.")