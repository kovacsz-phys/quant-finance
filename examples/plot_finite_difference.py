import csv
from pathlib import Path

import matplotlib.pyplot as plt

# Locate the CSV file in the project root.
project_dir = Path(__file__).resolve().parent.parent
csv_file = project_dir / "finite_difference_convergence.csv"

results = {
    "ExplicitEuler": {"steps": [], "call": [], "put": []},
    "ImplicitEuler": {"steps": [], "call": [], "put": []},
    "CrankNicolson": {"steps": [], "call": [], "put": []},
}

# Read numerical results.
with open(csv_file, newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        scheme = row["scheme"]
        results[scheme]["steps"].append(int(row["log_price_steps"]))
        results[scheme]["call"].append(float(row["call_error"]))
        results[scheme]["put"].append(float(row["put_error"]))

# Plot call and put convergence separately.
for option_type in ("call", "put"):

    plt.figure(figsize=(9, 6))

    for scheme, data in results.items():
        plt.loglog(
            data["steps"],
            data[option_type],
            "o-",
            label=scheme
        )

    # Second-order reference convergence: E(N) proportional to 1/N^2.
    reference_steps = results["ExplicitEuler"]["steps"]
    reference_errors = [
        results["ExplicitEuler"][option_type][0]
        * (reference_steps[0] / n) ** 2
        for n in reference_steps
    ]

    plt.loglog(
        reference_steps,
        reference_errors,
        "--",
        label="Second-order reference: O(1/N²)"
    )

    plt.xlabel("Number of Log-Price Grid Intervals")
    plt.ylabel("Absolute Pricing Error")

    plt.title(
        f"Finite-Difference {option_type.capitalize()} "
        "Pricing Convergence"
    )

    plt.grid(True, which="both")
    plt.legend()

    plt.tight_layout()

    output_file = project_dir / f"finite_difference_{option_type}_convergence.png"
    plt.savefig(output_file, dpi=300)

    print(f"Convergence plot saved to: {output_file}")

    plt.close()
