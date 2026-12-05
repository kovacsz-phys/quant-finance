import pandas as pd
import matplotlib.pyplot as plt

data = pd.read_csv("heston_convergence.csv")

steps = data["steps"]

# Analytical Heston reference prices.
analytical_call = 9.059507
analytical_put = 6.162582

# --------------------------------------------------
# Figure 1: Option-price convergence
# --------------------------------------------------

plt.figure(figsize=(10, 6))

plt.errorbar(
    steps, data["call_price"],
    yerr=1.96 * data["call_se"],
    marker="o", capsize=4,
    label="Call price (95% CI)"
)

plt.errorbar(
    steps, data["put_price"],
    yerr=1.96 * data["put_se"],
    marker="s", capsize=4,
    label="Put price (95% CI)"
)

plt.axhline(
    analytical_call, linestyle="--",
    label=f"Analytical call = {analytical_call:.6f}"
)

plt.axhline(
    analytical_put, linestyle=":",
    label=f"Analytical put = {analytical_put:.6f}"
)

plt.xscale("log", base=2)
plt.xlabel("Number of time steps")
plt.ylabel("Option price")
plt.title("Heston Monte Carlo: Time-Step Convergence")
plt.grid(True, alpha=0.3)
plt.legend()
plt.tight_layout()
plt.savefig("heston_price_convergence.png", dpi=300)
plt.show()

# --------------------------------------------------
# Figure 2: Absolute pricing errors
# --------------------------------------------------

plt.figure(figsize=(10, 6))

plt.plot(
    steps, data["call_error"],
    marker="o", label="Call absolute error"
)

plt.plot(
    steps, data["put_error"],
    marker="s", label="Put absolute error"
)

plt.xscale("log", base=2)
plt.yscale("log")
plt.xlabel("Number of time steps")
plt.ylabel("Absolute pricing error")
plt.title("Heston Monte Carlo: Error Against Analytical Prices")
plt.grid(True, alpha=0.3, which="both")
plt.legend()
plt.tight_layout()
plt.savefig("heston_pricing_error.png", dpi=300)
plt.show()

# --------------------------------------------------
# Figure 3: Monte Carlo standard errors
# --------------------------------------------------

plt.figure(figsize=(10, 6))

plt.plot(
    steps, data["call_se"],
    marker="o", label="Call standard error"
)

plt.plot(
    steps, data["put_se"],
    marker="s", label="Put standard error"
)

plt.xscale("log", base=2)
plt.yscale("log")
plt.xlabel("Number of time steps")
plt.ylabel("Standard error")
plt.title("Heston Monte Carlo: Sampling Uncertainty")
plt.grid(True, alpha=0.3, which="both")
plt.legend()
plt.tight_layout()
plt.savefig("heston_standard_errors.png", dpi=300)
plt.show()

# --------------------------------------------------
# Figure 4: Computational cost
# --------------------------------------------------

plt.figure(figsize=(10, 6))

plt.plot(
    steps, data["elapsed_ms"],
    marker="o", label="Runtime"
)

plt.xscale("log", base=2)
plt.yscale("log")
plt.xlabel("Number of time steps")
plt.ylabel("Runtime (ms)")
plt.title("Heston Monte Carlo: Computational Cost")
plt.grid(True, alpha=0.3, which="both")
plt.legend()
plt.tight_layout()
plt.savefig("heston_runtime.png", dpi=300)
plt.show()

# --------------------------------------------------
# Numerical summary
# --------------------------------------------------

print(f"Analytical call price: {analytical_call:.8f}")
print(f"Analytical put price:  {analytical_put:.8f}")

print("\nConvergence summary:")

for _, row in data.iterrows():
    print(
        f"{int(row['steps']):4d} steps | "
        f"Call error: {row['call_error']:.8f} | "
        f"Put error: {row['put_error']:.8f} | "
        f"Call SE: {row['call_se']:.8f} | "
        f"Put SE: {row['put_se']:.8f} | "
        f"Runtime: {row['elapsed_ms']:.2f} ms"
    )
