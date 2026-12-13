# Quantitative Finance Library

A modern C++20 library for quantitative finance, numerical methods, and financial derivatives pricing.

The project provides implementations of fundamental option pricing models, numerical algorithms, and performance-oriented computational methods. It emphasizes mathematical accuracy, efficient algorithms, modern C++ design, and rigorous testing.

It is being developed as a technical portfolio project demonstrating skills relevant to quantitative development, financial engineering, and high-performance C++ software engineering.

## Features

### 1. Black–Scholes Option Pricing

Analytical pricing of European call and put options using the Black–Scholes model.

Supported functionality:

- European call option pricing
- European put option pricing
- Standard normal cumulative distribution function
- Put–call parity
- Input validation and error handling

For a non-dividend-paying underlying asset, the European call price is

\[
C = S N(d_1)-Ke^{-rT}N(d_2),
\]

and the European put price is

\[
P = Ke^{-rT}N(-d_2)-SN(-d_1),
\]

where

\[
d_1 =
\frac{\ln(S/K)+(r+\sigma^2/2)T}
{\sigma\sqrt{T}},
\qquad
d_2=d_1-\sigma\sqrt{T}.
\]

The implementation evaluates the standard normal cumulative distribution function using `std::erfc`.

### 2. Option Greeks

Analytical calculation of the five standard option sensitivities:

- Delta
- Gamma
- Vega
- Theta
- Rho

Both call and put options are supported.

The implementation is validated using finite-difference approximations, providing an independent numerical check of the analytical derivatives.

### 3. Implied Volatility

Numerical estimation of implied volatility from observed European option prices.

The implementation uses a hybrid Newton–Raphson and bisection algorithm.

Key features:

- Separate call and put implied volatility functions
- Newton–Raphson iteration using analytical Vega
- Bisection fallback when a Newton step is unsuitable
- Option price bound validation
- Convergence tolerances and iteration limits
- Input validation and error handling

The hybrid approach combines the fast convergence of Newton–Raphson with the robustness of bracketed root finding.

### 4. CRR Binomial Option Pricing

Implementation of the Cox–Ross–Rubinstein (CRR) binomial model.

Supported functionality:

- European call and put options
- American call and put options
- Risk-neutral probability calculation
- Backward induction
- Early exercise evaluation for American options

The underlying asset follows a recombining binomial tree:

\[
S_{i,j}=S_0u^jd^{i-j},
\]

where

\[
u=e^{\sigma\sqrt{\Delta t}},
\qquad
d=\frac{1}{u},
\qquad
\Delta t=\frac{T}{N}.
\]

The risk-neutral probability is

\[
p=\frac{e^{r\Delta t}-d}{u-d}.
\]

Option values are calculated by backward induction:

\[
V_{i,j}=e^{-r\Delta t}
\left[pV_{i+1,j+1}+(1-p)V_{i+1,j}\right].
\]

For American options, the value at each node is the maximum of the continuation value and the immediate exercise value.

The backward-induction implementation requires:

- Time complexity: \(O(N^2)\)
- Space complexity: \(O(N)\)

A one-dimensional array is used instead of storing the entire binomial tree.

### 5. Direct European Binomial Pricing

An optimized algorithm for European options evaluates the terminal binomial probability distribution directly instead of performing backward induction.

The European option price is calculated as

\[
V_0=e^{-rT}\sum_{j=0}^{N}
\binom Nj p^j(1-p)^{N-j}
\max(S_0u^jd^{N-j}-K,0)
\]

for a call option. The put implementation uses the corresponding put payoff.

The algorithm calculates the probability at the mode of the binomial distribution using logarithms and evaluates the remaining probabilities through recurrence relations.

Additional numerical techniques include:

- Logarithmic probability calculation using `std::lgamma`
- Stable probability recurrence relations
- Compensated summation
- Constant additional memory usage

This reduces the computational complexity from

\[
O(N^2)
\]

to

\[
O(N),
\]

with \(O(1)\) additional space.

The direct algorithm is specifically intended for European options. The original backward-induction implementation is retained for American options, where early exercise must be considered.

### 6. Numerical Convergence Analysis

The project includes a convergence experiment comparing CRR European option prices against analytical Black–Scholes reference values.

The experiment evaluates pricing errors over increasing numbers of binomial steps.

For the tested parameter set, the numerical results exhibit approximately first-order convergence:

\[
E(N)=O\left(\frac{1}{N}\right).
\]

The convergence data can be exported to CSV and plotted using Python and Matplotlib.

The generated convergence plot is included in the repository as `binomial_convergence.png`.

### 7. Monte Carlo Option Pricing

Implementation of Monte Carlo pricing for European call and put options under the geometric Brownian motion model.

The terminal underlying asset price is simulated as

\[
S_T=S_0\exp\left[
\left(r-\frac{\sigma^2}{2}\right)T
+\sigma\sqrt{T}Z
\right],
\]

where \(Z\) is a standard normally distributed random variable.

The option price is estimated from discounted simulated payoffs:

\[
\hat V_0=
\frac{e^{-rT}}{M}
\sum_{i=1}^{M}
\text{Payoff}(S_T^{(i)}),
\]

where \(M\) is the number of simulated terminal asset prices.

Supported functionality:

- European call and put pricing
- Geometric Brownian motion simulation
- Pseudorandom normal sampling using `std::mt19937_64`
- Reproducible simulations through configurable random seeds
- Online calculation of sample mean and variance
- Standard error estimation
- Approximate 95% confidence intervals
- Input validation and numerical error handling

The implementation uses Welford's online algorithm to calculate the sample variance without storing individual simulation results.

The standard error is calculated as

\[
SE=\frac{s}{\sqrt{M}},
\]

where \(s\) is the sample standard deviation of the discounted payoffs.

The approximate 95% confidence interval is

\[
\hat V_0 \pm 1.96SE.
\]

This provides a measure of the statistical uncertainty associated with the Monte Carlo price estimate.

### 8. Variance Reduction: Antithetic Variates

The Monte Carlo implementation supports antithetic variates as a variance-reduction technique.

Instead of generating independent random numbers for every simulation, the algorithm generates pairs:

\[
Z,\quad -Z.
\]

The corresponding discounted payoffs are averaged:

\[
X_{\text{pair}}=
\frac{1}{2}
\left[
X(Z)+X(-Z)
\right].
\]

The estimator is then calculated using the pair averages as independent observations.

This exploits the negative correlation between paired payoffs to reduce the variance of the price estimator.

The standard error is calculated from the pair-average observations, correctly accounting for the dependence between the two payoffs within each pair.

Antithetic variates require an even number of simulated terminal asset prices.

### 9. Monte Carlo Convergence Analysis

The project includes experiments comparing Monte Carlo estimates against analytical Black–Scholes reference prices.

Simulation counts range from 1,000 to 5,000,000.

The experiments examine:

- Call and put pricing errors
- Standard error as a function of simulation count
- Empirical convergence order
- Comparison with the theoretical Monte Carlo convergence rate

For standard Monte Carlo simulation, the expected convergence relationship is

\[
SE(M)=O(M^{-1/2}),
\]

where \(M\) is the number of simulations.

The numerical experiments demonstrate convergence towards this theoretical rate.

The results are exported to CSV and visualized using Python and Matplotlib.

The generated convergence plot is included as `monte_carlo_convergence.png`.

### 10. Monte Carlo Variance-Reduction Benchmark

A comparative benchmark evaluates standard Monte Carlo against antithetic variates for European call and put options.

The experiment uses the following parameters:

| Parameter | Value |
|---|---:|
| Initial asset price | 100 |
| Strike price | 100 |
| Risk-free interest rate | 5% |
| Volatility | 20% |
| Time to maturity | 1 year |
| Simulation counts | 1,000–5,000,000 |

The benchmark measures median execution time over 20 repetitions and compares the standard errors of the two estimators.

At 5,000,000 simulated terminal asset prices, the following results were obtained:

| Metric | European Call | European Put |
|---|---:|---:|
| Standard MC standard error | 0.006584 | 0.003875 |
| Antithetic standard error | 0.004654 | 0.002964 |
| Variance reduction | 50.04% | 41.47% |
| Variance efficiency ratio | 2.00x | 1.71x |
| Execution speedup | 1.61x | 1.62x |

Variance reduction is calculated as

\[
1-\frac{SE_{\text{antithetic}}^2}
{SE_{\text{standard}}^2}.
\]

The variance efficiency ratio is

\[
\frac{SE_{\text{standard}}^2}
{SE_{\text{antithetic}}^2}.
\]

For the tested parameters, antithetic variates reduce the estimated variance by approximately 50% for the call option and 41% for the put option.

The results demonstrate that variance reduction can improve both statistical and computational efficiency.

These measurements are empirical results for the specified model parameters and implementation, rather than universal performance guarantees.

The benchmark generates the following visualizations:

- `monte_carlo_call_comparison.png` — standard error convergence for call options
- `monte_carlo_put_comparison.png` — standard error convergence for put options
- `monte_carlo_variance_reduction.png` — variance reduction across simulation counts
- `monte_carlo_speedup.png` — execution speedup across simulation counts

## 11. Binomial Performance Benchmarking

The project includes benchmarks comparing the original backward-induction algorithm with the optimized direct European pricing algorithm.

The following results were obtained on an Intel Core i5-8250U processor using a native optimized Release build.

Compiler optimization flags:

```text
-O3 -DNDEBUG -march=native
```

Benchmark results:

| Steps | Backward (ms) | Direct (ms) | Speedup |
|---:|---:|---:|---:|
| 500 | 0.0230 | 0.0026 | 8.93x |
| 1,000 | 0.0840 | 0.0050 | 16.87x |
| 2,000 | 0.3172 | 0.0123 | 25.82x |
| 3,000 | 1.5451 | 0.0179 | 86.18x |
| 4,000 | 5.4094 | 0.0236 | 229.30x |
| 5,000 | 13.1302 | 0.0288 | **456.02x** |

At 5,000 steps, direct European pricing is approximately 456 times faster than backward induction in this benchmark.

The measured performance is consistent with the expected difference in algorithmic complexity:

| Algorithm | Theoretical complexity | Measured scaling exponent |
|---|---:|---:|
| Backward induction | \(O(N^2)\) | Approximately 2.74 |
| Direct European pricing | \(O(N)\) | Approximately 1.04 |

The measured exponents are empirical results, not changes to the theoretical complexity. Hardware effects, including cache and memory behaviour, influence the observed timings.

The benchmark uses repeated measurements and reports median execution times. Results are hardware- and compiler-dependent.

## 12. Geometric Brownian Motion Path Simulation

The library implements simulation of asset-price paths following Geometric Brownian Motion (GBM).

The underlying asset follows the stochastic differential equation

\[
dS_t = rS_t\,dt+\sigma S_t\,dW_t,
\]

where \(r\) is the risk-free interest rate, \(\sigma\) is the volatility and \(W_t\) is a standard Wiener process.

The implementation uses the exact GBM transition:

\[
S_{t+\Delta t}
=
S_t\exp\left[
\left(r-\frac{\sigma^2}{2}\right)\Delta t
+\sigma\sqrt{\Delta t}Z
\right],
\]

where \(Z\) is a standard normally distributed random variable.

Supported functionality:

- Simulation of complete asset-price paths
- Exact GBM transitions rather than Euler discretisation
- Configurable number of time steps
- Reproducible simulations using configurable random seeds
- Input validation and numerical error handling

Each simulated path includes the initial asset price and all subsequent monitoring points.

### Statistical Validation

The project includes a statistical validation experiment comparing simulated terminal-price moments against their theoretical GBM values.

For a non-dividend-paying asset, the theoretical mean is

\[
E[S_T]=S_0e^{rT},
\]

and the theoretical variance is

\[
\operatorname{Var}(S_T)
=
S_0^2e^{2rT}\left(e^{\sigma^2T}-1\right).
\]

The validation experiment uses 50,000 simulated paths with 252 time steps.

For the tested parameters, the observed relative errors were approximately:

| Statistic | Relative error |
|---|---:|
| Mean | 0.057% |
| Variance | 0.110% |

These results provide an independent statistical validation of the GBM path simulator.

## 13. Asian Option Pricing

The library supports Monte Carlo pricing of arithmetic-average Asian call and put options.

Unlike standard European options, whose payoffs depend only on the terminal underlying asset price, Asian option payoffs depend on the average asset price observed over a sequence of monitoring dates.

For equally spaced monitoring dates, the arithmetic average is

\[
A_{\mathrm{arith}}
=
\frac{1}{n}\sum_{i=1}^{n}S_{t_i},
\]

where \(n\) is the number of monitoring dates.

The corresponding call and put payoffs are

\[
\max(A_{\mathrm{arith}}-K,0)
\]

and

\[
\max(K-A_{\mathrm{arith}},0),
\]

respectively.

Supported functionality:

- Arithmetic-average Asian call and put options
- Equally spaced monitoring dates
- Monte Carlo simulation using GBM paths
- Antithetic variates
- Standard error estimation
- Approximate 95% confidence intervals
- Reproducible simulations using configurable random seeds

### Analytical Geometric Asian Pricing

The implementation also provides analytical pricing for geometric-average Asian options under the same equally spaced monitoring convention.

The geometric average is

\[
A_{\mathrm{geo}}
=
\left(\prod_{i=1}^{n}S_{t_i}\right)^{1/n}.
\]

Under the GBM model, the logarithm of this average is normally distributed, allowing the geometric Asian option price to be calculated analytically.

This provides an analytical reference for validating the Monte Carlo implementation.

### Geometric Control Variates

The library implements a control-variate estimator using the analytically priced geometric Asian option as a control variate for the arithmetic Asian option.

The adjusted estimator is

\[
\hat V_{\mathrm{CV}}
=
\bar X-\beta(\bar Y-\mu_Y),
\]

where:

- \(\bar X\) is the simulated arithmetic Asian payoff mean.
- \(\bar Y\) is the simulated geometric Asian payoff mean.
- \(\mu_Y\) is the analytical geometric Asian option price.
- \(\beta\) is the estimated control-variate coefficient.

The coefficient is estimated using the sample covariance and variance of the simulated payoffs.

Online bivariate statistics are used to estimate the coefficient without storing the complete simulation sample.

### Variance-Reduction Results

The project includes comparative experiments evaluating:

- Standard Monte Carlo
- Antithetic variates
- Geometric control variates
- Combined antithetic variates and control variates

For 100,000 simulations, the geometric control variate reduced the estimated standard error substantially compared with standard Monte Carlo.

| Metric | Arithmetic Call | Arithmetic Put |
|---|---:|---:|
| Standard MC standard error | 0.025240 | 0.016644 |
| Control variate standard error | 0.000698 | 0.000414 |
| Approximate standard error improvement | 36x | 40x |
| Variance reduction | 99.92% | 99.94% |

These are empirical results for the tested parameters and simulation configuration.

The experiments demonstrate the effectiveness of using a closely correlated, analytically tractable option payoff as a control variate.

## 14. Barrier Option Pricing

The library supports Monte Carlo pricing of European-style barrier options under the Geometric Brownian Motion model.

Barrier options depend not only on the terminal underlying asset price but also on whether the asset price reaches a predefined barrier during the option's lifetime.

Four barrier types are supported:

| Barrier type | Description |
|---|---|
| Up-and-out | The option becomes invalid if the underlying reaches or exceeds the upper barrier. |
| Down-and-out | The option becomes invalid if the underlying reaches or falls below the lower barrier. |
| Up-and-in | The option becomes active only if the underlying reaches or exceeds the upper barrier. |
| Down-and-in | The option becomes active only if the underlying reaches or falls below the lower barrier. |

Both call and put options are supported.

### Discrete Barrier Monitoring

The implementation monitors the underlying asset price at equally spaced time intervals along each simulated GBM path.

A barrier event is detected when the simulated price reaches or crosses the specified barrier at a monitoring point.

The implementation therefore uses discrete monitoring rather than continuous barrier monitoring.

### Monte Carlo Estimation

The option value is estimated from discounted path-dependent payoffs:

\[
\hat V_0
=
\frac{e^{-rT}}{M}
\sum_{i=1}^{M}
\text{Payoff}\left(S^{(i)}_{0:T}\right),
\]

where \(M\) is the number of simulated paths.

Supported functionality:

- Up-and-out and down-and-out options
- Up-and-in and down-and-in options
- European call and put payoffs
- Discrete barrier monitoring
- Standard Monte Carlo simulation
- Antithetic variates
- Standard error estimation
- Approximate 95% confidence intervals
- Reproducible simulations using configurable random seeds
- Input validation and error handling

The implementation also supports validation through in-out parity: for matching contracts, an otherwise identical knock-in and knock-out option have complementary activation conditions. Their combined payoff equals the corresponding vanilla option payoff on each simulated path.

## 15. Finite-Difference Option Pricing

The library implements numerical solutions of the Black–Scholes partial differential equation (PDE) using three finite-difference schemes:

- Explicit Euler
- Implicit Euler
- Crank–Nicolson

The implementation uses a logarithmic-price grid, transforming the Black–Scholes PDE into an equation with constant coefficients.

### Black–Scholes PDE Transformation

The Black–Scholes equation is

\[
\frac{\partial V}{\partial t}
+\frac{1}{2}\sigma^2 S^2\frac{\partial^2 V}{\partial S^2}
+rS\frac{\partial V}{\partial S}
-rV=0.
\]

Introducing the transformed variables

\[
x=\ln(S/K), \qquad \tau=T-t,
\]

gives

\[
\frac{\partial V}{\partial \tau}
=
\frac{\sigma^2}{2}\frac{\partial^2 V}{\partial x^2}
+
\left(r-\frac{\sigma^2}{2}\right)
\frac{\partial V}{\partial x}
-rV.
\]

This formulation allows the use of a uniform grid in logarithmic price.

### Numerical Schemes

The implementation supports three time-discretisation methods:

| Scheme | Time accuracy | Stability |
|---|---|---|
| Explicit Euler | First order | Conditionally stable |
| Implicit Euler | First order | Unconditionally stable for the standard diffusion problem |
| Crank–Nicolson | Second order | Unconditionally stable for the standard diffusion problem |

The spatial derivatives are approximated using central finite differences.

The implicit schemes require solving a tridiagonal linear system, implemented using the Thomas algorithm.

The Explicit Euler implementation checks its numerical stability and monotonicity conditions and rejects configurations that violate them.

### Implementation Features

- European call and put pricing
- Logarithmic-price discretisation
- Explicit Euler, Implicit Euler and Crank–Nicolson schemes
- Central finite-difference spatial discretisation
- Tridiagonal system solver using the Thomas algorithm
- Linear interpolation in logarithmic price
- Boundary conditions based on European option asymptotics
- Input validation and error handling
- Comparison against analytical Black–Scholes prices

### Numerical Convergence Analysis

The implementation was validated against analytical Black–Scholes prices using the following parameters:

| Parameter | Value |
|---|---:|
| Initial asset price | 100 |
| Strike price | 100 |
| Risk-free rate | 5% |
| Volatility | 20% |
| Maturity | 1 year |

The spatial grid was refined from 50 to 400 intervals. The number of time steps was increased proportionally to the square of the spatial resolution to maintain Explicit Euler stability.

The following table shows the absolute call-pricing errors at 400 spatial intervals:

| Scheme | Absolute error |
|---|---:|
| Explicit Euler | 0.002192 |
| Implicit Euler | 0.002455 |
| Crank–Nicolson | 0.002323 |

All three methods exhibit approximately second-order convergence under this combined spatial and temporal refinement.

The observed convergence order is calculated as

\[
p =
\frac{\ln(E_N/E_{2N})}{\ln 2},
\]

where \(E_N\) and \(E_{2N}\) are the absolute pricing errors at two successive grid resolutions.

The numerical results approach an observed convergence order of approximately 2.

### Convergence Plots

The convergence experiments generate separate plots for call and put options:

- `finite_difference_call_convergence.png`
- `finite_difference_put_convergence.png`

The plots compare all three numerical schemes against a second-order reference convergence line.

## 16. American Option Pricing using Finite Differences

The finite-difference engine also supports American-style options, incorporating the early-exercise feature into the numerical solution.

Unlike European options, American options can be exercised before maturity. This introduces an early-exercise constraint into the Black–Scholes PDE problem.

### Early-Exercise Constraint

At each time step, the option value must be at least as large as its immediate exercise value:

\[
V(S,t) \geq \max(S-K,0)
\]

for calls, and

\[
V(S,t) \geq \max(K-S,0)
\]

for puts.

For the Explicit Euler scheme, the constraint is enforced by taking the maximum of the continuation value and the intrinsic value at each grid point.

For Implicit Euler and Crank–Nicolson, the resulting linear complementarity problem is solved using Projected Successive Over-Relaxation (PSOR).

### PSOR Solver

The PSOR implementation incorporates the early-exercise constraint directly into the iterative solution.

The solver uses:
- An over-relaxation parameter of 1.2
- A convergence tolerance of \(10^{-10}\)
- A maximum of 10,000 iterations
- Projection onto the intrinsic-value constraint during each iteration

The European-option implementation continues to use the Thomas algorithm for solving tridiagonal systems.

### Implementation Features

- American call and put pricing
- Early-exercise constraint at every time step
- Explicit Euler, Implicit Euler and Crank–Nicolson schemes
- PSOR solver for implicit American-option pricing
- Exercise-style-dependent boundary conditions
- Comparison against American CRR binomial prices

### Numerical Convergence Analysis

The implementation was validated against American CRR binomial prices using 2,000 time steps.

The experiment used the following parameters:

| Parameter | Value |
|---|---:|
| Initial asset price | 100 |
| Strike price | 100 |
| Risk-free interest rate | 5% |
| Volatility | 20% |
| Time to maturity | 1 year |

The reference prices from the 2,000-step American CRR model were:

| Option | CRR Reference Price |
|---|---:|
| American call | 10.44958378 |
| American put | 6.08998995 |

The finite-difference grids were refined from 50 to 400 spatial steps, with the number of time steps increasing proportionally to the square of the spatial grid size.

#### Absolute Pricing Errors at 400 Spatial Steps

| Scheme | Call Error | Put Error |
|---|---:|---:|
| Explicit Euler | 0.00119217 | 0.00220396 |
| Implicit Euler | 0.00142503 | 0.00256892 |
| Crank–Nicolson | 0.00128899 | 0.00238855 |

All three schemes show decreasing pricing errors under the combined spatial and temporal grid refinement.

The American call price also agrees with the European Black–Scholes call price, as expected for a non-dividend-paying underlying asset with a positive interest rate.

#### Convergence Plots

The following plots compare the finite-difference prices and absolute errors against the American CRR reference:

- `american_finite_difference_call_convergence.png`
- `american_finite_difference_call_error.png`
- `american_finite_difference_put_convergence.png`
- `american_finite_difference_put_error.png`


## 17. Heston Stochastic Volatility Model

The Heston model extends the Black–Scholes framework by allowing the instantaneous variance of the underlying asset to evolve stochastically.

Unlike the constant-volatility Black–Scholes model, the Heston model captures volatility clustering, mean reversion and correlation between asset-price movements and volatility changes.

### Model Dynamics

The Heston model is described by two coupled stochastic differential equations:

\[
dS_t = (r-q)S_t\,dt + \sqrt{v_t}S_t\,dW_t^S
\]

\[
dv_t = \kappa(\theta-v_t)\,dt
       + \xi\sqrt{v_t}\,dW_t^v
\]

where:

| Parameter | Description |
|---|---|
| \(S_t\) | Underlying asset price |
| \(v_t\) | Instantaneous variance |
| \(r\) | Risk-free interest rate |
| \(q\) | Continuous dividend yield |
| \(\kappa\) | Variance mean-reversion rate |
| \(\theta\) | Long-run variance |
| \(\xi\) | Volatility of variance |
| \(\rho\) | Correlation between the Brownian motions |

The correlation structure is:

\[
dW_t^S\,dW_t^v = \rho\,dt
\]

### Stochastic Path Simulation

The implementation uses the Full Truncation Euler discretisation scheme.

Negative variance values generated by the numerical discretisation are replaced by zero when evaluating the asset-price and variance dynamics.

The asset price is evolved using a log-Euler update, helping preserve positive simulated asset prices.

Implementation features:

- Correlated Brownian motion generation
- Full Truncation Euler variance discretisation
- Log-Euler asset-price evolution
- Reproducible simulations using configurable random seeds
- Validation of market and model parameters

### Heston Monte Carlo Option Pricing

European call and put options are priced by simulating Heston paths and discounting their terminal payoffs.

The implementation supports:

- Monte Carlo call and put pricing
- Standard error estimation
- 95% confidence intervals
- Antithetic variates for variance reduction
- Reproducible simulations
- Configurable simulation counts and time steps

Antithetic variates use pairs of simulations with opposite Gaussian shocks. The standard error is calculated from the independent pair averages.

### Analytical Heston Option Pricing

The library also implements semi-analytical European option pricing using the Heston characteristic function.

The implementation evaluates the Fourier integrals numerically using Simpson's rule.

The integration resolution and upper integration limit are configurable.

The analytical implementation provides:

- European call pricing
- European put pricing through put-call parity
- Numerical characteristic-function integration
- A constant-variance special case when volatility of variance is zero

This implementation provides an independent reference for validating the Monte Carlo pricing engine.

### Numerical Validation

The Heston implementation is tested through:

- Reproducibility of simulated paths and option prices
- Validation of positive asset prices and finite numerical results
- Put-call parity
- Agreement with Black–Scholes in the constant-variance limit
- Comparison of analytical and Monte Carlo prices
- Stability under increased Fourier integration resolution

### Monte Carlo Convergence Analysis

The convergence experiment compares Monte Carlo prices against analytical Heston reference prices.

The experiment uses the following parameters:

| Parameter | Value |
|---|---:|
| Initial asset price | 100 |
| Strike price | 100 |
| Risk-free interest rate | 5% |
| Dividend yield | 2% |
| Initial variance | 0.04 |
| Mean-reversion rate | 2.0 |
| Long-run variance | 0.04 |
| Volatility of variance | 0.30 |
| Brownian correlation | -0.70 |
| Maturity | 1 year |
| Monte Carlo simulations | 200,000 |
| Random seed | 42 |
| Variance reduction | Antithetic variates |

The analytical reference prices are:

| Option | Analytical Heston Price |
|---|---:|
| European call | 9.059507 |
| European put | 6.162582 |

The time-step convergence experiment uses 12, 24, 48, 96, 192, 384 and 768 steps.

At 768 time steps, the observed absolute pricing errors were:

| Option | Monte Carlo Price | Absolute Error |
|---|---:|---:|
| European call | 9.057072 | 0.002435 |
| European put | 6.161203 | 0.001379 |

Both errors are smaller than the corresponding Monte Carlo standard errors.

The errors do not decrease monotonically because the estimates contain both sampling uncertainty and time-discretisation error.

### Convergence Plots

The experiment generates the following plots:

- `heston_price_convergence.png`
- `heston_pricing_error.png`
- `heston_standard_errors.png`
- `heston_runtime.png`

The plots illustrate pricing convergence, absolute errors, statistical uncertainty and computational cost as the number of time steps increases.

## 18. SABR Stochastic Volatility Model

The library implements the Stochastic Alpha Beta Rho (SABR) model, a stochastic-volatility framework commonly used to model forward-price dynamics and volatility smiles.

### Model Dynamics

The SABR model is described by two coupled stochastic differential equations:

\[
dF_t = \alpha_t F_t^\beta\,dW_t^F
\]

\[
d\alpha_t = \nu\alpha_t\,dW_t^\alpha
\]

with correlated Brownian motions:

\[
dW_t^F\,dW_t^\alpha = \rho\,dt
\]

where:

| Parameter | Description |
|---|---|
| \(F_t\) | Forward price |
| \(\alpha_t\) | Instantaneous volatility scale |
| \(\beta\) | Elasticity parameter |
| \(\rho\) | Correlation between Brownian motions |
| \(\nu\) | Volatility of volatility |

### Stochastic Path Simulation

The implementation simulates forward-price and volatility paths using correlated Gaussian increments.

Features include:

- Log-Euler evolution of the forward when \(\beta=1\)
- Euler evolution for other beta values
- Projection to non-negative forward values when \(\beta>0\)
- Log-Euler evolution of the volatility process
- Correlated Brownian increments
- Reproducible simulations using configurable random seeds
- Input and parameter validation

For \(\beta=0\), the normal SABR model permits negative forward values.

### Hagan Implied-Volatility Approximation

The library implements Hagan's asymptotic implied-volatility approximations.

- Lognormal SABR approximation for \(\beta>0\)
- Normal SABR approximation for \(\beta=0\)
- Stable treatment of the \(z/x(z)\) expression near at-the-money
- Input and parameter validation

### Implied-Volatility Smile Generation

The library provides functions to generate complete lognormal and normal SABR volatility smiles from vectors of strikes. The output preserves the input strike ordering.

### SABR Parameter Calibration

The calibration routine estimates \(\alpha\), \(\rho\) and \(\nu\) from market implied volatilities while keeping \(\beta\) fixed.

The implementation uses bounded Nelder–Mead simplex optimization. The objective function is the root mean squared error between model and market implied volatilities.

Features include:

- Bounded optimization of \(\alpha\), \(\rho\) and \(\nu\)
- Fixed-\(\beta\) calibration
- Configurable iteration limit and convergence tolerance
- Root mean squared calibration error
- Iteration count and convergence status
- Parameter-bound and input validation

The `sabr_calibration` example generates a synthetic market volatility smile from known SABR parameters and calibrates the model from a different initial guess. This demonstrates parameter recovery and calibration accuracy.

## 19. Vasicek Interest Rate Model

The library implements the Vasicek model for the evolution of the short-term interest rate:

\[
dr_t = \kappa(\theta-r_t)\,dt+\sigma\,dW_t,
\]

where \(\kappa>0\) is the mean-reversion speed, \(\theta\) is the long-run mean rate, and \(\sigma\) is the short-rate volatility.

### Exact Gaussian Simulation

The Vasicek process has an exact Gaussian transition distribution. For a time step \(\Delta t\),

\[
r_{t+\Delta t}
=
\theta+(r_t-\theta)e^{-\kappa\Delta t}
+
\sigma\sqrt{\frac{1-e^{-2\kappa\Delta t}}{2\kappa}}\,Z,
\]

where \(Z\) is a standard normal random variable.

The implementation uses this exact transition rather than a discretized Euler scheme. It also supports the deterministic zero-volatility case and reproducible simulations using a configurable random seed.

### Analytical Moments and Bond Pricing

The expected short rate is

\[
\mathbb{E}[r_t]
=
\theta+(r_0-\theta)e^{-\kappa t},
\]

and its variance is

\[
\operatorname{Var}(r_t)
=
\frac{\sigma^2}{2\kappa}
\left(1-e^{-2\kappa t}\right).
\]

The model also provides analytical zero-coupon bond pricing:

\[
P(0,T)=A(T)e^{-B(T)r_0},
\]

with

\[
B(T)=\frac{1-e^{-\kappa T}}{\kappa},
\]

\[
A(T)=
\exp\left[
\left(\theta-\frac{\sigma^2}{2\kappa^2}\right)
(B(T)-T)
-\frac{\sigma^2 B(T)^2}{4\kappa}
\right].
\]

The implementation validates model parameters, initial rates, and time inputs.

## 20. CIR Interest Rate Model

The Cox–Ingersoll–Ross (CIR) model extends the Vasicek model by making the diffusion coefficient depend on the square root of the short rate:

\[
dr_t=\kappa(\theta-r_t)\,dt+\sigma\sqrt{r_t}\,dW_t.
\]

Here, \(\kappa>0\) is the mean-reversion speed, \(\theta>0\) is the long-run rate, and \(\sigma\geq0\) controls the volatility.

### Exact Noncentral Chi-Square Simulation

The CIR process has an exact transition distribution that can be expressed using a scaled noncentral chi-square random variable:

\[
r_{t+\Delta t}=cX,
\qquad
X\sim\chi'^2_{\nu}(\lambda),
\]

where

\[
c=\frac{\sigma^2(1-e^{-\kappa\Delta t})}{4\kappa},
\qquad
\nu=\frac{4\kappa\theta}{\sigma^2},
\]

and

\[
\lambda=
\frac{4\kappa e^{-\kappa\Delta t}r_t}
{\sigma^2(1-e^{-\kappa\Delta t})}.
\]

The noncentral chi-square distribution is sampled using a Poisson–Gamma mixture. This provides exact transitions without introducing the discretization bias associated with a basic Euler scheme.

### Positivity and the Feller Condition

The Feller condition is

\[
2\kappa\theta\geq\sigma^2.
\]

When this condition holds and the initial rate is positive, the process remains strictly positive. When it is violated, the process remains nonnegative but may reach zero.

The library provides a function to check the Feller condition and supports a zero initial rate.

### Analytical Moments and Bond Pricing

The expected short rate is

\[
\mathbb{E}[r_t]
=
\theta+(r_0-\theta)e^{-\kappa t},
\]

and the variance is

\[
\operatorname{Var}(r_t)
=
\frac{r_0\sigma^2}{\kappa}e^{-\kappa t}
\left(1-e^{-\kappa t}\right)
+
\frac{\theta\sigma^2}{2\kappa}
\left(1-e^{-\kappa t}\right)^2.
\]

The CIR model also supports analytical zero-coupon bond pricing:

\[
P(0,T)=A(T)e^{-B(T)r_0},
\]

where

\[
\gamma=\sqrt{\kappa^2+2\sigma^2},
\]

\[
B(T)=
\frac{2(1-e^{-\gamma T})}
{(\gamma+\kappa)(1-e^{-\gamma T})+2\gamma e^{-\gamma T}},
\]

and

\[
A(T)=
\left[
\frac{2\gamma e^{(\kappa+\gamma)T/2}}
{(\gamma+\kappa)(e^{\gamma T}-1)+2\gamma}
\right]^{2\kappa\theta/\sigma^2}.
\]

The zero-volatility case is handled using its deterministic limit. Input validation covers model parameters, initial rates, simulation settings, and bond maturities.

### Interest-Rate Model Calibration

The library supports calibration of both Vasicek and CIR short-rate
models to market zero-coupon bond yields. Market observations are
provided as maturities and continuously compounded annualized yields.

For a model-implied zero-coupon bond price \(P(0,T_i)\), the
continuously compounded yield is

\[
y_{\mathrm{model}}(T_i)
=
-\frac{\ln P(0,T_i)}{T_i}.
\]

Calibration minimizes the root mean squared error across the supplied
maturities:

\[
\mathrm{RMSE}
=
\sqrt{
\frac{1}{N}
\sum_{i=1}^{N}
\left(
y_{\mathrm{model}}(T_i)-y_{\mathrm{market}}(T_i)
\right)^2
}.
\]

The implementation uses a bounded Nelder–Mead optimizer. Users supply
an initial parameter guess and explicit lower and upper bounds for
mean-reversion speed, long-run rate, and volatility. The optimizer
works with normalized parameters so that parameters with different
numerical scales can be handled consistently.

The calibration result contains the fitted parameters, yield RMSE,
iteration count, and a convergence flag. The CIR calibration does not
impose the Feller condition as a default parameter constraint.

A single yield curve does not necessarily identify all model
parameters uniquely. Consequently, convergence and goodness of fit
should be assessed separately from parameter recovery.

#### Example

Build and run the calibration example:

    cmake -S . -B build
    cmake --build build -j2
    ./build/interest_rate_calibration

The example generates separate synthetic yield curves from known
Vasicek and CIR parameter sets, then calibrates each model to its
corresponding curve.

## 21. Bond Analytics and Portfolio Risk

The library provides additional tools for analysing fixed-income securities and measuring interest-rate risk. These functions complement the Vasicek and CIR short-rate models by providing general-purpose bond pricing, yield, duration, and convexity calculations.

### Zero-Coupon Bond Yields

Given the price \(P(0,T)\) of a zero-coupon bond with maturity \(T\), its continuously compounded yield is

\[
y(T)=-\frac{\ln P(0,T)}{T}.
\]

The function `zero_coupon_yield` calculates this yield from the bond maturity and price. It accepts negative yields but requires a strictly positive maturity and bond price.

### Forward Interest Rates

The continuously compounded forward rate between maturities \(T_1\) and \(T_2\), where \(T_2>T_1\), is

\[
f(T_1,T_2)
=
\frac{\ln P(0,T_1)-\ln P(0,T_2)}
{T_2-T_1}.
\]

The instantaneous forward rate is defined as

\[
f(0,T)=-\frac{\partial \ln P(0,T)}{\partial T}.
\]

The library implements `forward_rate` and `instantaneous_forward_rate`. The latter estimates the derivative numerically using finite differences, with central differences where possible and a second-order forward difference near zero maturity.

Both functions can be used with bond prices obtained from different term-structure models, including Vasicek and CIR.

### Bond Pricing from Cash Flows

A fixed-income instrument can be represented by a collection of cash flows:

\[
\{(t_i,C_i)\}_{i=1}^{N},
\]

where \(t_i\) is the payment time and \(C_i\) is the corresponding cash-flow amount.

For a continuously compounded yield \(y\), the bond price is

\[
P(y)=\sum_{i=1}^{N} C_i e^{-yt_i}.
\]

The function `bond_price_from_yield` evaluates this expression. Cash-flow amounts must be nonnegative, while negative yields are permitted.

### Duration

Macaulay duration measures the present-value-weighted average time of the bond's cash flows:

\[
D_{\mathrm{Mac}}
=
\frac{\displaystyle\sum_{i=1}^{N}t_i C_i e^{-yt_i}}
{\displaystyle P(y)}.
\]

For continuously compounded yields, modified duration is equal to Macaulay duration:

\[
D_{\mathrm{mod}}=D_{\mathrm{Mac}}.
\]

Duration provides a first-order measure of the sensitivity of a bond's price to changes in its yield:

\[
\frac{\Delta P}{P}\approx-D_{\mathrm{mod}}\Delta y.
\]

The functions `macaulay_duration` and `modified_duration` calculate these measures.

### Convexity

Convexity captures the second-order sensitivity of a bond's price to yield changes. Under continuous compounding, it is defined as

\[
\mathcal{C}
=
\frac{1}{P(y)}
\sum_{i=1}^{N}t_i^2 C_i e^{-yt_i}.
\]

A second-order approximation to the relative price change is therefore

\[
\frac{\Delta P}{P}
\approx
-D_{\mathrm{mod}}\Delta y
+\frac{1}{2}\mathcal{C}(\Delta y)^2.
\]

The function `bond_convexity` calculates this measure.

### Bond Portfolio Analytics

A portfolio consists of multiple bond positions. Each position contains a bond's cash flows and a quantity representing the number of units held. Positive quantities represent long positions, while negative quantities represent short positions.

For positions \(j=1,\ldots,M\), the portfolio value is

\[
P_{\mathrm{portfolio}}(y)
=
\sum_{j=1}^{M}q_jP_j(y),
\]

where \(q_j\) is the position quantity and \(P_j(y)\) is the individual bond price.

Portfolio duration is calculated as the market-value-weighted average of the individual bond durations:

\[
D_{\mathrm{portfolio}}
=
\frac{\displaystyle\sum_{j=1}^{M}q_jP_jD_j}
{\displaystyle P_{\mathrm{portfolio}}}.
\]

Similarly, portfolio convexity is

\[
\mathcal{C}_{\mathrm{portfolio}}
=
\frac{\displaystyle\sum_{j=1}^{M}q_jP_j\mathcal{C}_j}
{\displaystyle P_{\mathrm{portfolio}}}.
\]

The implementation provides three functions:

- `bond_portfolio_price`: calculates the total portfolio value.
- `bond_portfolio_duration`: calculates market-value-weighted portfolio duration.
- `bond_portfolio_convexity`: calculates market-value-weighted portfolio convexity.

Short positions are supported. Duration and convexity calculations require a strictly positive total portfolio value so that the resulting risk measures are well-defined.

### Input Validation

The bond analytics and risk modules validate cash-flow times, cash-flow amounts, yields, maturities, bond prices, portfolio positions, and numerical results. Invalid inputs and non-finite calculations are rejected with exceptions.

### Numerical Experiment

Run `./build/bond_analytics` to compare Vasicek and CIR yield curves, calculate forward rates, and evaluate individual bond and portfolio risk.

For the illustrative portfolio at a 4% continuously compounded yield:

- Market value: 1485.367482
- Duration: 4.915638 years
- Convexity: 25.500345

## 22. Interest Rate Derivatives

The library implements Monte Carlo pricing of caplets and floorlets under the Vasicek and Cox–Ingersoll–Ross (CIR) short-rate models.

### Caplet and Floorlet Pricing

A caplet or floorlet is a single-period interest-rate option with reset date \(T_1\), payment date \(T_2\), accrual period \(\delta=T_2-T_1\), strike rate \(K\), and notional \(N\).

The payoff at the reset date can be expressed using a zero-coupon bond maturing at \(T_2\). Let \(P(T_1,T_2)\) denote its price at the reset date. The caplet and floorlet values at \(T_1\) are

\[
V_{\mathrm{caplet}}(T_1)
=
N\max\left(1-(1+\delta K)P(T_1,T_2),0\right),
\]

\[
V_{\mathrm{floorlet}}(T_1)
=
N\max\left((1+\delta K)P(T_1,T_2)-1,0\right).
\]

These expressions correspond to a put and a call, respectively, on a zero-coupon bond.

The present value is obtained by discounting the reset-date payoff using the accumulated short rate:

\[
V(0)
=
\mathbb{E}^{\mathbb{Q}}
\left[
e^{-\int_0^{T_1}r(s)\,ds}
V(T_1)
\right],
\]

where \(\mathbb{Q}\) denotes the risk-neutral measure.

### Vasicek Model

The Vasicek model describes the short rate using an Ornstein–Uhlenbeck process:

\[
dr_t=a(b-r_t)\,dt+\sigma\,dW_t,
\]

where \(a\) is the mean-reversion speed, \(b\) is the long-run rate, and \(\sigma\) is the volatility.

The implementation uses exact Gaussian transitions for simulating the short rate and the analytical Vasicek zero-coupon bond pricing formula to calculate the conditional bond price at the reset date.

The following functions are provided:

- `vasicek_caplet_price_mc`: Monte Carlo caplet pricing.
- `vasicek_floorlet_price_mc`: Monte Carlo floorlet pricing.

### CIR Model

The Cox–Ingersoll–Ross model is defined by

\[
dr_t=a(b-r_t)\,dt+\sigma\sqrt{r_t}\,dW_t.
\]

The square-root diffusion preserves nonnegative short rates.

The implementation samples exact CIR transitions using the noncentral chi-square distribution, represented through a Poisson–gamma mixture. Analytical CIR zero-coupon bond prices are used to calculate the conditional bond price at the reset date.

The following functions are provided:

- `cir_caplet_price_mc`: Monte Carlo caplet pricing.
- `cir_floorlet_price_mc`: Monte Carlo floorlet pricing.

### Monte Carlo Methodology

For each simulation, the short-rate process is evolved from time zero to the reset date. The accumulated short rate is approximated using the trapezoidal rule:

\[
\int_0^{T_1}r(s)\,ds
\approx
\sum_{j=0}^{n-1}
\frac{r_j+r_{j+1}}{2}\Delta t.
\]

The resulting discount factor is combined with the caplet or floorlet payoff calculated from the analytical conditional zero-coupon bond price.

Although the short-rate transitions are exact, the numerical approximation of the integrated short rate introduces time-discretization error.

The Monte Carlo estimator uses Welford's online algorithm to calculate the sample variance and standard error. A 95% confidence interval is reported using the normal approximation:

\[
\widehat V
\pm 1.96\,\mathrm{SE}(\widehat V).
\]

### Input Validation

The implementation checks model parameters, initial rates, reset and payment dates, strike rates, notionals, simulation counts, time steps, simulated rates, discount factors, bond prices, and numerical payoffs.

Negative short rates are permitted under the Vasicek model, whereas the CIR implementation enforces nonnegative rates.

### Numerical Experiment

Run `./build/interest_rate_derivatives` to compare caplet and floorlet prices under both short-rate models.

The example uses an initial rate of 4%, a reset date of one year, a payment date of 1.25 years, a 4% strike, a notional of 1,000,000, and 100,000 Monte Carlo simulations.

For seed 42, the estimated prices are:

| Model | Instrument | Price |
|---|---|---:|
| Vasicek | Caplet | 1724.888139 |
| Vasicek | Floorlet | 524.340604 |
| CIR | Caplet | 1823.725742 |
| CIR | Floorlet | 491.969172 |

The example also reports standard errors and 95% confidence intervals for all four estimates.

## Technology Stack

| Technology | Purpose |
|---|---|
| C++20 | Core implementation |
| CMake | Build system |
| Ninja | Build backend |
| GCC / G++ | C++ compiler |
| Google Test | Unit testing |
| Python | Numerical analysis and plotting |
| Matplotlib | Visualization |
| Git | Version control |

## Project Structure

```text
quant-finance/
├── include/quant/
│   ├── asian.hpp
│   ├── bond_analytics.hpp
│   ├── bond_portfolio.hpp
│   ├── bond_risk.hpp
│   ├── barrier.hpp
│   ├── binomial.hpp
│   ├── black_scholes.hpp
│   ├── cir.hpp
│   ├── finite_difference.hpp
│   ├── gbm.hpp
│   ├── greeks.hpp
│   ├── heston.hpp
│   ├── heston_analytical.hpp
│   ├── heston_monte_carlo.hpp
│   ├── implied_volatility.hpp
│   ├── local_volatility.hpp
│   ├── local_volatility_monte_carlo.hpp
│   ├── monte_carlo.hpp
│   ├── sabr.hpp
│   ├── sabr_calibration.hpp
│   ├── vasicek.hpp
│   └── volatility_surface.hpp
├── src/
│   ├── asian.cpp
│   ├── bond_analytics.cpp
│   ├── bond_portfolio.cpp
│   ├── bond_risk.cpp
│   ├── barrier.cpp
│   ├── binomial.cpp
│   ├── binomial_direct.cpp
│   ├── black_scholes.cpp
│   ├── cir.cpp
│   ├── finite_difference.cpp
│   ├── gbm.cpp
│   ├── greeks.cpp
│   ├── heston.cpp
│   ├── heston_analytical.cpp
│   ├── heston_monte_carlo.cpp
│   ├── implied_volatility.cpp
│   ├── local_volatility.cpp
│   ├── local_volatility_monte_carlo.cpp
│   ├── main.cpp
│   ├── monte_carlo.cpp
│   ├── sabr.cpp
│   ├── sabr_calibration.cpp
│   ├── sabr_implied_volatility.cpp
│   ├── vasicek.cpp
│   └── volatility_surface.cpp
├── tests/
│   ├── test_asian.cpp
│   ├── test_bond_analytics.cpp
│   ├── test_bond_portfolio.cpp
│   ├── test_bond_risk.cpp
│   ├── test_barrier.cpp
│   ├── test_binomial.cpp
│   ├── test_black_scholes.cpp
│   ├── test_cir.cpp
│   ├── test_finite_difference.cpp
│   ├── test_gbm.cpp
│   ├── test_greeks.cpp
│   ├── test_heston.cpp
│   ├── test_heston_analytical.cpp
│   ├── test_heston_monte_carlo.cpp
│   ├── test_implied_volatility.cpp
│   ├── test_local_volatility.cpp
│   ├── test_local_volatility_monte_carlo.cpp
│   ├── test_monte_carlo.cpp
│   ├── test_sabr.cpp
│   ├── test_vasicek.cpp
│   └── test_volatility_surface.cpp
├── examples/
│   ├── american_finite_difference.cpp
│   ├── asian_comparison.cpp
│   ├── asian_control_variate.cpp
│   ├── binomial_benchmark.cpp
│   ├── binomial_comparison.cpp
│   ├── binomial_convergence.cpp
│   ├── finite_difference_convergence.cpp
│   ├── gbm_statistics.cpp
│   ├── heston_convergence.cpp
│   ├── monte_carlo_comparison.cpp
│   ├── monte_carlo_convergence.cpp
│   ├── monte_carlo_variance_reduction.cpp
│   ├── plot_american_finite_difference.py
│   ├── plot_asian_comparison.py
│   ├── plot_asian_control_variate.py
│   ├── plot_convergence.py
│   ├── plot_finite_difference.py
│   ├── plot_heston_convergence.py
│   ├── plot_monte_carlo.py
│   ├── plot_monte_carlo_comparison.py
│   ├── sabr_calibration.cpp
│   └── bond_analytics.cpp.cpp
```

## Requirements

- C++20-compatible compiler (GCC or Clang)
- CMake 3.20 or newer
- Ninja
- Google Test
- Python 3
- Matplotlib (for plotting convergence and benchmark results)

On Ubuntu, the main dependencies can be installed using:

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    cmake \
    ninja-build \
    libgtest-dev \
    python3 \
    python3-venv \
    python3-pip
```

## Building the Project

Clone the repository:

```bash
git clone https://github.com/kovacsz-phys/quant-finance.git

cd quant-finance
```

Configure a Release build:

```bash
cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release
```

Compile:

```bash
cmake --build build -j2
```

Run the example application:

```bash
./build/option_pricing
```

## Running the Tests

Run the complete test suite:

```bash
ctest --test-dir build --output-on-failure
```
The current test suite contains **391 tests** covering:

- Black–Scholes call and put pricing
- Option Greeks and finite-difference verification
- Implied volatility recovery and invalid input handling
- CRR European and American option pricing
- Put–call parity
- Binomial convergence towards Black–Scholes prices
- Direct pricing versus backward induction
- Direct European pricing convergence and numerical stability
- Monte Carlo call and put pricing
- Reproducibility with fixed random seeds
- Standard error and confidence interval calculations
- Antithetic variates pricing and reproducibility
- Variance reduction for call and put options
- GBM path simulation and input validation
- Heston stochastic-volatility path simulation
- Heston Monte Carlo call and put pricing
- Heston antithetic variates and statistical validation
- Analytical Heston characteristic-function pricing
- Heston pricing convergence and numerical validation
- SABR stochastic path simulation and correlated Brownian increments
- Hagan lognormal and normal implied-volatility approximations
- SABR lognormal and normal volatility smile generation
- SABR parameter calibration and synthetic parameter recovery
- SABR calibration parameter bounds and iteration-limit handling
- Vasicek exact Gaussian short-rate path simulation and reproducibility
- Vasicek analytical expected rate, variance, and zero-coupon bond pricing
- CIR exact noncentral chi-square short-rate path simulation
- CIR nonnegative rates, analytical moments, and zero-coupon bond pricing
- CIR Feller condition checks and input validation
- Zero-coupon bond yield calculations
- Continuously compounded forward and instantaneous forward rates
- Bond pricing from cash flows
- Macaulay duration, modified duration, and convexity
- Bond portfolio pricing, weighted duration, and convexity
- Short positions and portfolio input validation
- Statistical validation of GBM terminal-price mean and variance
- Arithmetic and geometric Asian option pricing
- Analytical geometric Asian option pricing
- Asian option antithetic variates
- Geometric control variates and variance reduction
- Barrier option pricing for all four barrier types
- Barrier in-out parity
- Barrier option antithetic variates and reproducibility
- Explicit Euler, Implicit Euler and Crank–Nicolson finite-difference pricing
- Finite-difference convergence towards Black–Scholes prices
- American finite-difference call and put pricing
- American early-exercise constraints and comparison against CRR binomial prices
- Explicit Euler stability and invalid input handling
- Input validation and error handling across pricing models

**All 391 tests pass successfully.**

## Performance Benchmarking

To configure a native optimized Release build for the current processor:

```bash
cmake -S . -B build-native \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -march=native"
```

Compile:

```bash
cmake --build build-native -j2
```

### Binomial benchmarks

Run the direct-versus-backward-induction comparison:

```bash
./build-native/binomial_comparison
```

Run the original backward-induction benchmark for a specific number of steps:

```bash
./build-native/binomial_benchmark 5000
```

### Monte Carlo experiments

Run the convergence experiment:

```bash
./build-native/monte_carlo_convergence
```

Run the variance-reduction benchmark:

```bash
./build-native/monte_carlo_variance_reduction
```

Run the standard-versus-antithetic comparison:

```bash
./build-native/monte_carlo_comparison
```

The Monte Carlo comparison generates `monte_carlo_comparison.csv`.

### Geometric Brownian Motion

Run the statistical validation experiment:

```bash
./build-native/gbm_statistics
```

This experiment compares the simulated terminal-price mean and variance against their theoretical GBM values.

### Asian option experiments

Run the standard-versus-antithetic comparison:

```bash
./build-native/asian_comparison
```

Run the geometric control-variate comparison:

```bash
./build-native/asian_control_variate
```

The experiments generate CSV data for analysing pricing accuracy, standard errors, variance reduction and execution time.

### Finite-Difference experiments

Run the finite-difference convergence analysis:

```bash
./build-native/finite_difference_convergence
```

Run the American finite-difference convergence analysis:

```bash
./build/american_finite_difference
```

### Heston stochastic-volatility experiments

Run the Heston Monte Carlo convergence experiment:

    ./build/heston_convergence

The experiment generates `heston_convergence.csv`, containing option prices, standard errors, confidence intervals, absolute pricing errors and execution times.

Generate the Heston convergence plots:

    python examples/plot_heston_convergence.py

The experiment generates four plots comparing Monte Carlo results against analytical Heston reference prices.

### SABR calibration experiment

Run the SABR calibration example:

```bash
./build/sabr_calibration
```
The example generates a synthetic lognormal SABR volatility smile using known model parameters. It then calibrates \(\alpha\), \(\rho\) and \(\nu\), keeping \(\beta\) fixed.

The output reports:
- Calibration convergence status
- Number of optimization iterations
- Root mean squared calibration error
- Market and calibrated implied volatilities
- Absolute volatility errors
The example demonstrates recovery of the parameters used to generate the synthetic market smile.

### Plotting results

Create and activate a Python virtual environment:

```bash
python3 -m venv .venv

source .venv/bin/activate

pip install numpy pandas matplotlib
```

Generate the binomial convergence plot:

```bash
python examples/plot_convergence.py
```

Generate the Monte Carlo convergence plot:

```bash
python examples/plot_monte_carlo.py
```

Generate the Monte Carlo comparison plots:

```bash
python examples/plot_monte_carlo_comparison.py
```

Generate the Asian option comparison plots:

```bash
python examples/plot_asian_comparison.py
```

Generate the Asian option control-variate plots:

```bash
python examples/plot_asian_control_variate.py
```

Generate the finite-difference convergence plots:

```bash
python examples/plot_finite_difference.py
```
Generate the American finite-difference convergence plots:

```bash
python examples/plot_american_finite_difference.py
```

The `-march=native` option enables processor-specific optimizations. Such binaries may not be portable to older or different processor architectures.

Benchmark results depend on the processor, compiler, optimization flags, and system load. They should be interpreted as measurements of the tested implementation and environment.

## European Swaption Pricing

The library implements Monte Carlo pricing of European payer and receiver
swaptions under the Vasicek and Cox–Ingersoll–Ross (CIR) short-rate models.

A European swaption gives its holder the right, but not the obligation, to
enter an underlying interest-rate swap at a specified expiry time.

### Contract specification

The swaption is characterized by:

- Initial short rate \(r_0\)
- Expiry time \(T_0\)
- Fixed swap rate \(K\)
- Notional amount \(N\)
- Payment dates \(T_1,\ldots,T_n\), where
  \(T_0<T_1<\cdots<T_n\)

The accrual fractions are calculated from consecutive payment dates:

\[
\delta_1=T_1-T_0,
\qquad
\delta_i=T_i-T_{i-1},\quad i=2,\ldots,n.
\]

### Swaption payoff

At expiry, the underlying payer swap has value

\[
V_{\mathrm{payer}}(T_0)
=
N\left[
1-P(T_0,T_n)
-K\sum_{i=1}^{n}\delta_iP(T_0,T_i)
\right],
\]

where \(P(T_0,T_i)\) denotes the model zero-coupon bond price at expiry.

The European payer swaption payoff is

\[
\Pi_{\mathrm{payer}}(T_0)
=
N\max\left(
1-P(T_0,T_n)
-K\sum_{i=1}^{n}\delta_iP(T_0,T_i),
0
\right).
\]

The corresponding receiver swaption payoff is

\[
\Pi_{\mathrm{receiver}}(T_0)
=
N\max\left(
P(T_0,T_n)-1
+K\sum_{i=1}^{n}\delta_iP(T_0,T_i),
0
\right).
\]

Both payoffs are discounted to the initial valuation time.

### Monte Carlo methodology

The short-rate process is simulated from the initial time to the
swaption expiry. The discount factor along each simulated path is
approximated using trapezoidal integration:

\[
D(0,T_0)
\approx
\exp\left(
-\sum_{j=0}^{m-1}
\frac{r_j+r_{j+1}}{2}\Delta t
\right),
\]

where \(m\) is the number of simulation steps and
\(\Delta t=T_0/m\).

At expiry, the underlying swap is valued using the analytical
zero-coupon bond pricing functions of the corresponding short-rate
model.

The discounted payoff is calculated for each simulated path. The
Monte Carlo price is the sample mean:

\[
V_0\approx
\frac{1}{M}\sum_{k=1}^{M}
D^{(k)}(0,T_0)\Pi^{(k)}(T_0),
\]

where \(M\) is the number of simulations.

The implementation also calculates the sample standard error and
an approximate 95% confidence interval:

\[
\widehat V_0
\pm 1.96\,\mathrm{SE}(\widehat V_0).
\]

### Short-rate models

Both models use exact transitions for the short-rate process.

**Vasicek model**

The Gaussian transition is

\[
r_{t+\Delta t}
=
\theta+(r_t-\theta)e^{-\kappa\Delta t}
+
\sigma
\sqrt{\frac{1-e^{-2\kappa\Delta t}}{2\kappa}}Z,
\]

where \(Z\) is a standard normal random variable.

**Cox–Ingersoll–Ross model**

The CIR process is

\[
dr_t=\kappa(\theta-r_t)\,dt
+\sigma\sqrt{r_t}\,dW_t.
\]

Its exact transition distribution is noncentral chi-square.
The implementation samples this distribution using a Poisson-gamma
mixture.

The short-rate transitions are exact in distribution. The pathwise
discount integral is approximated using the trapezoidal rule.

## Testing and Validation

The project uses Google Test for automated unit testing.

Numerical implementations are validated through:

- Analytical reference values
- Put–call parity
- Finite-difference approximations
- Finite-difference grid-refinement convergence for call and put options   across all three schemes
- Cross-validation between independent pricing algorithms
- Reproducibility checks
- Statistical error estimation
- Input validation and error handling

The goal is to combine mathematical correctness with maintainable, efficient C++ implementations.

## Bermudan Swaption Pricing

The project implements Bermudan payer and receiver swaption pricing
under the Vasicek and Cox–Ingersoll–Ross (CIR) short-rate models
using Longstaff–Schwartz least-squares Monte Carlo (LSMC).

Unlike European swaptions, Bermudan swaptions can be exercised on
multiple predetermined dates. The holder chooses whether to exercise
at each eligible date by comparing the immediate exercise value
with the estimated continuation value.

### Longstaff–Schwartz Method

The implementation simulates short-rate paths and estimates
continuation values through least-squares regression.

At each exercise date, the algorithm:

1. Calculates the intrinsic swaption value.
2. Identifies in-the-money paths.
3. Regresses discounted future cash flows against a quadratic
   polynomial basis of the current short rate.
4. Exercises when the intrinsic value exceeds the estimated
   continuation value.
5. Discounts the selected exercise cash flow to the valuation date.

The regression basis uses a constant, the standardized short rate,
and its square.

### Short-Rate Models

Both Vasicek and CIR implementations use exact transitions
for the short-rate process. The pathwise discount integral is
approximated using the trapezoidal rule.

The implementation supports:

- Bermudan payer swaptions under Vasicek.
- Bermudan receiver swaptions under Vasicek.
- Bermudan payer swaptions under CIR.
- Bermudan receiver swaptions under CIR.

### Example

Build and run the example:

    cmake -S . -B build
    cmake --build build -j2
    ./build/bermudan_swaptions

The example uses three exercise dates, four fixed-leg payment dates,
and 20,000 Monte Carlo simulations.

### Numerical Considerations

The Longstaff–Schwartz exercise policy is estimated and valued
on the same simulated paths in the current implementation.
Consequently, in-sample regression can introduce bias in the
estimated option value. The reported Monte Carlo standard error
does not account for uncertainty in the estimated exercise policy.

The pathwise discount integral is also subject to time-discretization
error from the trapezoidal approximation.

## European Zero-Coupon Bond Options

The project implements analytical pricing of European call and put
options on zero-coupon bonds under the Vasicek and
Cox–Ingersoll–Ross (CIR) short-rate models.

A bond option expiring at time \(S\), written on a zero-coupon bond
maturing at time \(T>S\), has payoff

\[
\max(P(S,T)-K,0)
\]

for a call, and

\[
\max(K-P(S,T),0)
\]

for a put, where \(K\) is the strike and \(P(S,T)\) is the bond
price at option expiry.

### Vasicek Model

Under the Vasicek model, the future short rate is Gaussian and the
zero-coupon bond price is lognormally distributed at a fixed future
time. The option price therefore has a Black-style analytical form:

\[
C=P(0,T)N(d_1)-KP(0,S)N(d_2),
\]

\[
Q=KP(0,S)N(-d_2)-P(0,T)N(-d_1),
\]

where \(N\) is the standard normal cumulative distribution function.
The implementation evaluates this formula using the bond-price
volatility implied by the Vasicek model.

### CIR Model

Under the CIR model, the analytical bond-option formula is expressed
using noncentral chi-square cumulative distribution functions.
The implementation evaluates these distributions through a
Poisson mixture of regularized incomplete gamma functions.

The put price is obtained from the call price using put–call parity:

\[
Q=C+KP(0,S)-P(0,T).
\]

### Numerical Handling

Both implementations include deterministic branches for zero
option expiry and zero volatility. Input validation checks the
option expiry, bond maturity, and strike.

### Example

Build and run the example:

    cmake -S . -B build
    cmake --build build -j2
    ./build/bond_options

The example reports call and put prices under both short-rate models.

## European Coupon-Bond Options

The project implements European call and put options on coupon-bearing
bonds under the Vasicek and Cox–Ingersoll–Ross (CIR) short-rate models.

The implementation uses Jamshidian's decomposition. For a coupon bond
with positive cash flows \(C_i\), payment dates \(T_i\), and option
expiry \(S\), its value at expiry is

\[
B(S)=\sum_{i=1}^{n}C_iP(S,T_i).
\]

A critical short rate \(r^*\) is determined such that

\[
\sum_{i=1}^{n}C_iP(S,T_i;r^*)=K,
\]

where \(K\) is the coupon-bond option strike. The corresponding
zero-coupon bond strikes are

\[
K_i=P(S,T_i;r^*).
\]

The coupon-bond option is then decomposed into a portfolio of
zero-coupon bond options:

\[
C_{\mathrm{coupon}}
=\sum_{i=1}^{n}C_iC_{\mathrm{ZCB}}(S,T_i,K_i),
\]

\[
P_{\mathrm{coupon}}
=\sum_{i=1}^{n}C_iP_{\mathrm{ZCB}}(S,T_i,K_i).
\]

The implementation reuses the analytical zero-coupon bond option
pricing routines developed for the Vasicek and CIR models.

### Supported Features

- European call options on coupon-bearing bonds under Vasicek.
- European put options on coupon-bearing bonds under Vasicek.
- European call options on coupon-bearing bonds under CIR.
- European put options on coupon-bearing bonds under CIR.
- Numerical solution of the critical short rate using bisection.
- Input validation for payment dates and positive cash flows.
- Handling of CIR strikes above the maximum attainable bond value.

The standard Jamshidian decomposition requires strictly positive
cash flows and strictly increasing payment dates after option expiry.

### Example

Build and run the example:

    cmake -S . -B build
    cmake --build build -j2
    ./build/coupon_bond_options

The example compares coupon-bond call and put prices under both
short-rate models using the same coupon schedule and option strike.

## Interest-Rate Model Validation

The project includes numerical validation of the analytical zero-coupon
bond pricing formulas for the Vasicek and Cox–Ingersoll–Ross (CIR)
short-rate models.

Under either model, a zero-coupon bond price can be expressed as the
expected value of the stochastic discount factor:

\[
P(0,T)=
\mathbb{E}\left[
\exp\left(-\int_0^T r_t\,dt\right)
\right].
\]

The validation compares this expectation with the corresponding
analytical bond price.

### Monte Carlo Method

The implementation uses the following procedure:

1. Simulate short-rate paths using the models' exact transition
   distributions at equally spaced time points.
2. Approximate the integrated short rate using the trapezoidal rule.
3. Calculate the pathwise discount factor.
4. Estimate the bond price as the sample mean of the discount factors.
5. Calculate the Monte Carlo standard error from the sample variance.

Although the short-rate transitions are sampled exactly, the
time integral is approximated numerically. Consequently, the estimator
is subject to both Monte Carlo sampling error and time-discretisation
error.

### Convergence Analysis

The validation example examines two experiments:

- **Sampling convergence:** increase the number of simulated paths
  while keeping the time grid fixed.
- **Time-grid refinement:** increase the number of time steps while
  keeping the number of simulated paths fixed.

The first experiment illustrates the reduction in sampling uncertainty
as the simulation count increases. The second examines the effect of
the numerical integration grid. Its results must be interpreted in
light of Monte Carlo noise, which can obscure the time-discretisation
bias.

### Example

Build and run the validation example:

    cmake -S . -B build
    cmake --build build -j2
    ./build/zero_coupon_mc_validation

The example reports analytical bond prices, Monte Carlo estimates,
standard errors, and estimation differences for both short-rate models.

## Interest-Rate Derivative Calibration

The project supports calibration of Vasicek and Cox–Ingersoll–Ross
(CIR) short-rate model parameters to European swaption market prices.

The calibration uses the analytical European coupon-bond option
pricers and Jamshidian's decomposition. A payer swaption is represented
as a put on a fixed-coupon bond, while a receiver swaption is represented
as a call on the same bond.

### Market Quotes

Each market quote is represented by `SwaptionMarketQuote`, containing:

- Option expiry, measured from today.
- Fixed-leg payment times, also measured from today.
- Fixed swap rate.
- Notional.
- Swaption type (`Payer` or `Receiver`).
- Observed market price.

Payment times must be strictly increasing and later than the option
expiry. The implementation constructs the corresponding coupon-bond
cash flows from the fixed rate, notional, and accrual periods.

At least three quotes are required to calibrate the three model
parameters.

### Calibration Method

The objective function minimizes the mean squared pricing error
normalized by notional:

\[
J(\boldsymbol{\theta}) =
\frac{1}{N}\sum_{i=1}^{N}
\left(
\frac{V_i^{\mathrm{model}}(\boldsymbol{\theta})
      -V_i^{\mathrm{market}}}{N_i}
\right)^2,
\]

where \(N\) is the number of market quotes and \(N_i\) is the
notional of quote \(i\).

The reported root-mean-square error is the square root of this
objective.

Optimization uses the bounded Nelder–Mead implementation shared
with the yield-curve calibration module. To improve robustness
against local minima and sensitivity to the initial guess, the
swaption calibrator uses deterministic multi-start optimization:
the supplied initial guess is supplemented by a grid of 27 starting
points in normalized parameter space.

Separate parameter bounds are provided for the Vasicek and CIR
models. The Vasicek long-run rate may be negative, whereas the CIR
long-run rate must be strictly positive.

### Supported Features

- Calibration of Vasicek parameters to European payer and receiver
  swaption prices.
- Calibration of CIR parameters to European payer and receiver
  swaption prices.
- Analytical pricing through coupon-bond options and Jamshidian's
  decomposition.
- Bounded three-parameter optimization.
- Deterministic multi-start optimization.
- Validation of market quotes, payment schedules, initial rates,
  and parameter bounds.
- Configurable optimizer iteration limit and convergence tolerance.

### API Example

Include the calibration header:

    #include "quant/interest_rate_derivative_calibration.hpp"

A market quote can be constructed as follows:

    using namespace quant;

    std::vector<SwaptionMarketQuote> market_quotes{
        {
            1.0, {2.0, 3.0, 4.0, 5.0, 6.0},
            0.04, 1'000'000.0, SwaptionType::Payer, 12'500.0
        },
        {
            2.0, {3.0, 4.0, 5.0, 6.0, 7.0},
            0.045, 1'000'000.0, SwaptionType::Receiver, 15'000.0
        },
        {
            3.0, {4.0, 5.0, 6.0, 7.0, 8.0},
            0.05, 1'000'000.0, SwaptionType::Payer, 18'000.0
        }
    };

The final value is the illustrative market price, not a model-generated
calibration target.

A collection of market quotes can then be calibrated under the
Vasicek model:

    std::vector<SwaptionMarketQuote> market_quotes{
        quote
        // Add further market quotes with different expiries and tenors.
    };

    const VasicekParameters initial_guess{
        0.6, 0.07, 0.025
    };

    const VasicekCalibrationBounds bounds{
        0.1, 1.5,
        0.02, 0.15,
        0.005, 0.08
    };

    const auto result = calibrate_vasicek_swaptions(
        0.04,
        market_quotes,
        initial_guess,
        bounds
    );

    if (result.converged)
    {
        // Access calibrated parameters and pricing RMSE.
        const auto parameters = result.parameters;
        const double rmse = result.root_mean_squared_error;
    }

The corresponding CIR interface is `calibrate_cir_swaptions`,
which accepts `CIRParameters` and `CIRCalibrationBounds`.

The returned calibration result includes the calibrated model
parameters, root-mean-square pricing error, iteration count, and
convergence status.


## Interest-Rate Derivative Risk Analytics

The project provides finite-difference model-parameter sensitivities for
European swaptions under the Vasicek and Cox–Ingersoll–Ross (CIR)
short-rate models.

### Model-Parameter Sensitivities

For a swaption price \(V\), the implementation estimates sensitivities
with respect to the three short-rate model parameters:

- Mean-reversion rate (\(\kappa\)).
- Long-run mean rate (\(\theta\)).
- Short-rate volatility (\(\sigma\)).

The derivatives are calculated numerically using finite differences.
Central differences are used when both parameter perturbations remain
inside the valid parameter domain. Forward differences are used at
lower parameter boundaries, including zero volatility.

The default perturbation size is \(10^{-5}\) for each parameter and can
be adjusted through `SwaptionSensitivityOptions`.

### Supported Models

The API provides:

- `vasicek_swaption_model_sensitivities`
- `cir_swaption_model_sensitivities`

Both functions return a `SwaptionModelSensitivities` structure
containing the model price and the three parameter sensitivities.

Prices are calculated using the analytical coupon-bond option
(Jamshidian decomposition) implementations. The market price stored
in the input quote is not used in the risk calculation.

### Interpretation

These quantities measure the sensitivity of the swaption price to
changes in the short-rate model parameters. They are not yield-curve
DV01 or key-rate duration measures.

Curve-based risk analytics require explicit yield-curve perturbations
and are treated separately.

### Example

Build and run the example:

    cmake --build build -j2
    ./build/interest_rate_derivative_risk

The example reports the payer swaption price and its mean-reversion,
long-run-rate, and volatility sensitivities under both Vasicek and
CIR parameterizations.

### Validation

The implementation is tested against independent repricing with
bumped model parameters. Tests cover both models, payer and receiver
swaptions, zero-volatility boundary handling, invalid parameters,
invalid sensitivity steps, and malformed payment schedules.


## Swaption Yield-Curve Risk Analytics

The project provides market-curve-based European swaption pricing and
yield-curve risk analytics using continuously compounded zero-coupon
yields.

Unlike the Vasicek and CIR model-parameter sensitivities described
above, these analytics measure the effect of perturbations to the
market zero-yield curve.

### Yield-Curve Representation

The implementation uses `ZeroCouponYieldCurve`, which stores:

- Maturities in years.
- Continuously compounded annualized zero yields.

Discount factors are calculated as

\[
P(0,T)=e^{-z(T)T},
\]

where \(z(T)\) is the interpolated continuously compounded zero rate.

Zero rates are linearly interpolated between curve nodes. Flat
zero-rate extrapolation is used outside the supplied maturity range.
Curve nodes may be supplied in any order, but maturities must be
positive and unique.

### European Swaption Pricing

The implementation supports European payer and receiver swaptions
under two market volatility conventions:

- Black lognormal volatility.
- Bachelier normal volatility.

The forward swap rate is calculated from the discount curve:

\[
F =
\frac{P(0,T_0)-P(0,T_n)}
{\displaystyle\sum_{i=1}^{n}\Delta_iP(0,T_i)},
\]

where \(T_0\) is the option expiry, \(T_i\) are the fixed-leg payment
dates, and \(\Delta_i\) are the corresponding accrual fractions.

The denominator is the fixed-leg swap annuity.

The swaption price is the notional multiplied by the annuity and the
corresponding option value on the forward swap rate.

Black pricing requires positive forward and strike rates. Bachelier
pricing also supports negative rates.

The implementation uses a single-curve framework: the same
zero-coupon curve is used for discounting and forwarding.

### Parallel and Key-Rate DV01

Curve risk is calculated by repricing the swaption after perturbing
the zero-yield curve.

The parallel DV01 is defined as

\[
\mathrm{DV01}_{\mathrm{parallel}} =
\frac{V(\mathbf{z}+\Delta z)-V(\mathbf{z}-\Delta z)}{2},
\]

where all zero yields are shifted by the default bump
\(\Delta z=10^{-4}\), corresponding to one basis point.

Key-rate DV01 measures the price change associated with a localized
one-basis-point shift at each curve maturity.

Triangular interpolation weights distribute each key-rate
perturbation between adjacent curve nodes. These weights form a
partition of unity, so the sum of the key-rate DV01s approximates
the parallel DV01, up to finite-difference numerical error.

The returned risk measures are signed price changes. Their signs
depend on the swaption, market curve, and volatility convention.

### API

Include the public header:

    #include "quant/swaption_curve_risk.hpp"

Construct a zero-yield curve:

    using namespace quant;

    const ZeroCouponYieldCurve curve{
        {0.5, 1.0, 2.0, 3.0, 5.0, 7.0, 10.0},
        {0.028, 0.030, 0.032, 0.034, 0.036, 0.037, 0.038}
    };

Define a payer swaption with Black lognormal volatility:

    const SwaptionCurveRiskQuote quote{
        1.0,
        {2.0, 3.0, 4.0, 5.0},
        0.035,
        1'000'000.0,
        SwaptionType::Payer,
        0.20,
        SwaptionVolatilityType::Lognormal
    };

Calculate its price and curve risk:

    const double price = price_swaption_from_curve(curve, quote);

    const SwaptionCurveRiskResult risk =
        swaption_curve_risk(curve, quote);

    const double parallel_dv01 = risk.parallel_dv01;
    const std::vector<double> key_rate_dv01 = risk.key_rate_dv01;

The volatility convention can be changed to
`SwaptionVolatilityType::Normal` to use Bachelier pricing.

The default curve bump is one basis point. It can be adjusted through
`SwaptionCurveRiskOptions`.

### Example

Build and run:

    cmake --build build -j2
    ./build/swaption_curve_risk

The example reports Black and Bachelier swaption prices, parallel
DV01, individual key-rate DV01s, and the difference between aggregate
key-rate and parallel risk.

### Validation

The unit tests cover zero-rate interpolation, discount factors,
unsorted curve nodes, Black and Bachelier pricing, payer-receiver
parity, negative-rate support, parallel and key-rate risk, aggregation
of key-rate risk, original curve-node ordering, zero-volatility
pricing, and invalid input handling.

## Swaption Effective-Duration Analytics

The project provides parallel and key-rate effective-duration analytics
for European payer and receiver swaptions using a market
zero-coupon yield curve.

The implementation uses central finite differences to measure price
sensitivity to parallel and localized yield-curve shifts.

### Effective Duration

For a swaption with current value \(V_0\), parallel effective duration
is defined as

\[
D_{\mathrm{parallel}}
=
-\frac{\Delta V_{\mathrm{parallel}}}
{V_0\,\Delta y},
\]

where \(\Delta V_{\mathrm{parallel}}\) is the signed price change
associated with a positive parallel yield-curve bump \(\Delta y\).

The key-rate effective duration at curve node \(i\) is

\[
D_i^{\mathrm{key}}
=
-\frac{\Delta V_i}
{V_0\,\Delta y},
\]

where \(\Delta V_i\) is the corresponding price change from a
localized shift around that curve maturity.

The default bump size is \(10^{-4}\), corresponding to one basis
point. Custom bump sizes are supported through
`SwaptionCurveRiskOptions`.

### Key-Rate Decomposition

Key-rate durations measure the sensitivity of the swaption value to
individual regions of the zero-yield curve.

Their sum should approximately reproduce the parallel effective
duration:

\[
D_{\mathrm{parallel}}
\approx
\sum_i D_i^{\mathrm{key}}.
\]

Small differences can arise from numerical finite-difference
approximations.

### Interpretation

These are effective durations obtained by repricing the swaption
after perturbing the market yield curve. They are not conventional
bond modified durations.

Because swaptions are nonlinear instruments, effective duration
can be negative depending on the option type and market conditions.

The implementation supports both Black lognormal and Bachelier
normal volatility conventions.

A strictly positive finite swaption price is required for duration
normalization.

### C++ Interface

Include the public header:

    #include "quant/swaption_curve_duration.hpp"

The result structure is:

    struct SwaptionCurveDurationResult {
        double price;
        double parallel_effective_duration;
        std::vector<double> key_rate_effective_durations;
    };

Calculate effective durations:

    const SwaptionCurveDurationResult duration =
        swaption_curve_duration(curve, quote);

Key-rate results retain the original ordering of the supplied
yield-curve nodes.

### Example

Build and run:

    cmake -S . -B build
    cmake --build build -j2
    ./build/swaption_curve_duration

The example reports swaption prices, parallel effective durations,
individual key-rate effective durations, and the difference between
their aggregate and the parallel result for both Black and
Bachelier volatility conventions.

### Validation

The unit tests cover payer and receiver swaptions, finite duration
results, aggregation of key-rate durations, custom bump-size
normalization, preservation of original curve-node ordering, and
invalid bump-size handling.

## Swaption Effective-Convexity Analytics

The project calculates parallel and key-rate effective convexities for
European payer and receiver swaptions using market zero-coupon yield curves.

The implementation supports both Black lognormal and Bachelier normal
volatility conventions and uses central second-order finite differences.

For a parallel curve shift \(h\), effective convexity is

\[
C_{\mathrm{parallel}} =
\frac{V(y+h)-2V(y)+V(y-h)}{V(y)h^2}.
\]

For key-rate node \(i\), the corresponding localized shift gives

\[
C_i^{\mathrm{key}} =
\frac{V(y_i+h)-2V(y_i)+V(y_i-h)}{V(y)h^2}.
\]

The default bump is \(10^{-4}\), corresponding to one basis point.
A custom bump can be supplied through `SwaptionCurveRiskOptions`.

Key-rate convexities are returned in the original curve-node order.
Unlike first-order key-rate sensitivities, key-rate convexities do not
generally sum to parallel convexity: parallel convexity also contains
cross-gamma terms between curve nodes.

The implementation requires a positive, finite swaption price and a
positive, finite bump size.

Public interface:

- `quant/swaption_curve_convexity.hpp`
- `SwaptionCurveConvexityResult`
- `swaption_curve_convexity(...)`

Build and run the example:

```bash
cmake -S . -B build
cmake --build build -j2
./build/swaption_curve_convexity
Unit tests cover payer and receiver swaptions, Black and Bachelier
conventions, direct finite-difference consistency, curve-node ordering,
custom bump sizes, zero-price rejection, and invalid bump sizes.

## Swaption Curve Cross-Gamma Analytics

The project calculates the full key-rate cross-gamma matrix for
European payer and receiver swaptions using market zero-coupon yield
curves.

Both Black lognormal and Bachelier normal volatility conventions
are supported.

For key-rate nodes \(i\) and \(j\), the normalized cross-gamma is

\[
\Gamma_{ij} =
\frac{1}{V_0}
\frac{\partial^2 V}{\partial y_i \partial y_j}.
\]

Diagonal elements are calculated using central second differences:

\[
\Gamma_{ii} =
\frac{V(y_i+h)-2V_0+V(y_i-h)}
{V_0h^2}.
\]

Off-diagonal elements use a four-point central mixed difference:

\[
\Gamma_{ij} =
\frac{
V_{++}-V_{+-}-V_{-+}+V_{--}}
{4V_0h^2},
\qquad i\ne j.
\]

The matrix is symmetric and is returned in the original curve-node
order. Its entries include both individual key-rate convexities and
cross-gamma interactions.

A parallel curve shift moves all key-rate nodes simultaneously.
Consequently, the sum of all matrix entries approximates the parallel
effective convexity. Small numerical differences can arise from
finite-difference truncation.

The default bump is \(10^{-4}\), corresponding to one basis point.
A custom bump can be supplied through `SwaptionCurveRiskOptions`.

Public interface:

- `quant/swaption_curve_cross_gamma.hpp`
- `SwaptionCurveCrossGammaResult`
- `swaption_curve_cross_gamma(...)`

Build and run:

```bash
cmake -S . -B build
cmake --build build -j2
./build/swaption_curve_cross_gamma
```

Unit tests cover matrix symmetry, direct mixed finite differences,
parallel-convexity consistency, Black and Bachelier conventions,
payer and receiver swaptions, original curve-node ordering, custom
bump sizes, zero-price rejection, invalid volatility quotes, and invalid bump sizes.

## Swaption Curve Cross-Vanna Analytics

The project calculates the sensitivity of swaption curve risk to
changes in implied volatility. The normalized key-rate cross-vanna
for curve node \(i\) is

\[
\mathcal{V}_i =
\frac{1}{V_0}
\frac{\partial^2 V}{\partial y_i\,\partial\sigma},
\]

where \(V_0\) is the base swaption price, \(y_i\) is the corresponding
key-rate curve shift, and \(\sigma\) is the quoted volatility.

A four-point central finite difference is used:

\[
\mathcal{V}_i \approx
\frac{
V(y_i+h_y,\sigma+h_\sigma)
-V(y_i+h_y,\sigma-h_\sigma)
-V(y_i-h_y,\sigma+h_\sigma)
+V(y_i-h_y,\sigma-h_\sigma)
}{
4V_0h_yh_\sigma
}.
\]

The same calculation is performed for a parallel shift of all curve
nodes. Key-rate results are returned in the original curve-node order.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. Curve and volatility
bump sizes are independently configurable through
`SwaptionCurveCrossVannaOptions`. The volatility bump must be smaller
than the quoted volatility to permit a central difference.

Public interface:

- `quant/swaption_curve_cross_vanna.hpp`
- `SwaptionCurveCrossVannaOptions`
- `SwaptionCurveCrossVannaResult`
- `swaption_curve_cross_vanna(...)`

Build and run:

```bash
cmake -S . -B build
cmake --build build -j2
./build/swaption_curve_cross_vanna
```
Unit tests cover direct key-rate and parallel mixed finite differences,
Black and Bachelier conventions, payer and receiver swaptions,
original curve-node ordering, invalid volatility quotes, and invalid
bump sizes.


## Swaption Volatility Vomma Analytics

The project calculates the second-order sensitivity of swaption price
to changes in implied volatility. The normalized volatility vomma
(also called volga) is

\[
\operatorname{Vomma}_{\mathrm{norm}}
=
\frac{1}{V_0}
\frac{\partial^2 V}{\partial \sigma^2},
\]

where \(V_0\) is the base swaption price and \(\sigma\) is the quoted
volatility.

A three-point central finite difference is used:

\[
\operatorname{Vomma}_{\mathrm{norm}}
\approx
\frac{
V(\sigma+h)-2V_0+V(\sigma-h)
}{
V_0h^2
}.
\]

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through `SwaptionVolatilityVommaOptions` and
must be smaller than the quoted volatility.

Public interface:

- `quant/swaption_volatility_vomma.hpp`
- `SwaptionVolatilityVommaOptions`
- `SwaptionVolatilityVommaResult`
- `swaption_volatility_vomma(...)`

Build and run:

```bash
cmake -S . -B build
cmake --build build -j2
./build/swaption_volatility_vomma
Unit tests cover direct finite-difference consistency, Black and
Bachelier conventions, payer and receiver swaptions, custom volatility
bumps, and invalid volatility quotes and bump sizes.

## Swaption Volatility-Curve Vomma Analytics

The project calculates the second-order sensitivity of swaption price
to changes in individual nodes of an implied-volatility term structure.

The normalized key-rate volatility vomma for node \(i\) is

\[
\operatorname{Vomma}_{i,\mathrm{norm}}
=
\frac{1}{V_0}
\frac{\partial^2 V}{\partial \sigma_i^2},
\]

where \(V_0\) is the base swaption price and \(\sigma_i\) is the
volatility at node \(i\).

The normalized parallel volatility-curve vomma is

\[
\operatorname{Vomma}_{\mathrm{parallel,norm}}
=
\frac{1}{V_0}
\frac{\partial^2 V}{\partial \sigma_{\mathrm{parallel}}^2}.
\]

Both sensitivities are calculated using a three-point central
finite difference:

\[
\frac{\partial^2 V}{\partial \sigma^2}
\approx
\frac{V(\sigma+h)-2V_0+V(\sigma-h)}{h^2}.
\]

The volatility curve uses linear interpolation between maturity
nodes and flat extrapolation outside the node range. The swaption's
expiry determines the interpolated volatility used for pricing.

Key-rate results retain the original input-node ordering. The
parallel sensitivity shifts every volatility node simultaneously.
It is not generally equal to the sum of key-rate vommas because
mixed second-order sensitivities between different nodes are not
included in that sum.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through
`SwaptionVolatilityCurveVommaOptions`.

Public interface:

- `quant/swaption_volatility_curve_vomma.hpp`
- `SwaptionVolatilityCurve`
- `SwaptionVolatilityCurveVommaOptions`
- `SwaptionVolatilityCurveVommaResult`
- `swaption_volatility_curve_vomma(...)`

## Swaption Volatility-Curve Ultima Analytics

The project calculates the third-order sensitivity of swaption price
to changes in individual nodes of an implied-volatility term structure.

The normalized key-rate volatility ultima for node \(i\) is

\[
\operatorname{Ultima}_{i,\mathrm{norm}}
=
\frac{1}{V_0}
\frac{\partial^3 V}{\partial \sigma_i^3},
\]

where \(V_0\) is the base swaption price and \(\sigma_i\) is the
volatility at node \(i\).

The normalized parallel volatility-curve ultima is

\[
\operatorname{Ultima}_{\mathrm{parallel,norm}}
=
\frac{1}{V_0}
\frac{\partial^3 V}{\partial \sigma_{\mathrm{parallel}}^3}.
\]

Both sensitivities use a five-point central finite-difference stencil:

\[
\frac{\partial^3 V}{\partial \sigma^3}
\approx
\frac{
V(\sigma+2h)-2V(\sigma+h)+2V(\sigma-h)-V(\sigma-2h)
}{2h^3}.
\]

The volatility curve uses linear interpolation between maturity
nodes and flat extrapolation outside the node range. The swaption's
expiry determines the interpolated volatility used for pricing.

Key-rate results retain the original input-node ordering. The
parallel sensitivity shifts every volatility node simultaneously.
It is not generally equal to the sum of key-rate ultimas because
mixed third-order sensitivities between different nodes are not
included in that sum.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through
`SwaptionVolatilityCurveUltimaOptions`. The bump must be less than
half of every node volatility to keep all five stencil evaluations
strictly positive.

Public interface:

- `quant/swaption_volatility_curve_ultima.hpp`
- `SwaptionVolatilityCurveUltimaOptions`
- `SwaptionVolatilityCurveUltimaResult`
- `swaption_volatility_curve_ultima(...)`

Build and run:

```bash
cmake --build build -j2
./build/swaption_volatility_curve_ultima
Unit tests cover direct finite-difference consistency, original
node ordering, Black and Bachelier conventions, payer and receiver
swaptions, custom bumps, and invalid curves and bump sizes.


## Swaption Volatility-Curve Color Analytics

The project calculates the fourth-order sensitivity of swaption price
to changes in individual nodes of an implied-volatility term structure.

The normalized key-rate volatility color for node \(i\) is

\[
\operatorname{Color}_{i,\mathrm{norm}}
=
\frac{1}{V_0}
\frac{\partial^4 V}{\partial \sigma_i^4},
\]

where \(V_0\) is the base swaption price and \(\sigma_i\) is the
volatility at node \(i\).

The normalized parallel volatility-curve color is

\[
\operatorname{Color}_{\mathrm{parallel,norm}}
=
\frac{1}{V_0}
\frac{\partial^4 V}{\partial \sigma_{\mathrm{parallel}}^4}.
\]

Both sensitivities use a five-point central finite-difference stencil:

\[
\frac{\partial^4 V}{\partial \sigma^4}
\approx
\frac{
V(\sigma-2h)-4V(\sigma-h)+6V(\sigma)
-4V(\sigma+h)+V(\sigma+2h)
}{h^4}.
\]

The volatility curve uses linear interpolation between maturity
nodes and flat extrapolation outside the node range. The swaption's
expiry determines the interpolated volatility used for pricing.

Key-rate results retain the original input-node ordering. The
parallel sensitivity shifts every volatility node simultaneously.
It is not generally equal to the sum of key-rate colors because
mixed fourth-order sensitivities are not included in that sum.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through
`SwaptionVolatilityCurveColorOptions`. The default bump is 0.01;
it must be less than half of every node volatility to keep all
five stencil evaluations strictly positive.

Public interface:

- `quant/swaption_volatility_curve_color.hpp`
- `SwaptionVolatilityCurveColorOptions`
- `SwaptionVolatilityCurveColorResult`
- `swaption_volatility_curve_color(...)`

Build and run:

```bash
cmake --build build -j2
./build/swaption_volatility_curve_color
Unit tests cover direct finite-difference consistency, original
node ordering, Black and Bachelier conventions, payer and receiver
swaptions, custom bumps, and invalid curves and bump sizes.

## Swaption Volatility-Curve Speed Analytics

The project calculates the fifth-order sensitivity of swaption price
to changes in individual nodes of an implied-volatility term structure.

The normalized key-rate volatility speed for node \(i\) is

\[
\operatorname{Speed}_{i,\mathrm{norm}}
=
\frac{1}{V_0}
\frac{\partial^5 V}{\partial \sigma_i^5},
\]

where \(V_0\) is the base swaption price and \(\sigma_i\) is the
volatility at node \(i\).

The normalized parallel volatility-curve speed is

\[
\operatorname{Speed}_{\mathrm{parallel,norm}}
=
\frac{1}{V_0}
\frac{\partial^5 V}{\partial \sigma_{\mathrm{parallel}}^5}.
\]

Both sensitivities use a seven-point central finite-difference stencil:

\[
\frac{\partial^5 V}{\partial \sigma^5}
\approx
\frac{
-V(\sigma-3h)+4V(\sigma-2h)-5V(\sigma-h)
+5V(\sigma+h)-4V(\sigma+2h)+V(\sigma+3h)
}{2h^5}.
\]

The volatility curve uses linear interpolation between maturity
nodes and flat extrapolation outside the node range. The swaption's
expiry determines the interpolated volatility used for pricing.

Key-rate results retain the original input-node ordering. The
parallel sensitivity shifts every volatility node simultaneously.
It is not generally equal to the sum of key-rate speeds because
mixed fifth-order sensitivities are not included in that sum.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through
`SwaptionVolatilityCurveSpeedOptions`. The default bump is 0.01;
it must be less than one third of every node volatility to keep all
seven stencil evaluations strictly positive.

Long-double accumulation is used for the finite-difference numerator
to reduce intermediate cancellation.

Public interface:

- `quant/swaption_volatility_curve_speed.hpp`
- `SwaptionVolatilityCurveSpeedOptions`
- `SwaptionVolatilityCurveSpeedResult`
- `swaption_volatility_curve_speed(...)`

Build and run:

```bash
cmake --build build -j2
./build/swaption_volatility_curve_speed
Unit tests cover direct finite-difference consistency, original
node ordering, Black and Bachelier conventions, payer and receiver
swaptions, custom bumps, and invalid curves and bump sizes.

## Swaption Volatility-Curve Jerk Analytics

The project calculates normalized sixth-order sensitivity of swaption
price to changes in an implied-volatility term structure.

The normalized key-rate sensitivity for volatility node \(i\) is

\[
\operatorname{Jerk}_{i,\mathrm{norm}}
=
\frac{1}{V_0}
\frac{\partial^6 V}{\partial \sigma_i^6},
\]

where \(V_0\) is the base swaption price and \(\sigma_i\) is the
volatility at node \(i\).

The normalized parallel volatility-curve sensitivity is

\[
\operatorname{Jerk}_{\mathrm{parallel,norm}}
=
\frac{1}{V_0}
\frac{\partial^6 V}{\partial \sigma_{\mathrm{parallel}}^6}.
\]

Both sensitivities use the seven-point central finite-difference stencil:

\[
\frac{\partial^6 V}{\partial \sigma^6}
\approx
\frac{
V(\sigma-3h)-6V(\sigma-2h)+15V(\sigma-h)-20V(\sigma)
+15V(\sigma+h)-6V(\sigma+2h)+V(\sigma+3h)
}{h^6}.
\]

The volatility curve uses linear interpolation between maturity
nodes and flat extrapolation outside the node range. The swaption's
expiry determines the interpolated volatility used for pricing.

Key-rate results retain the original input-node ordering. The
parallel sensitivity shifts every volatility node simultaneously.
It is not generally equal to the sum of key-rate sensitivities because
mixed sixth-order sensitivities are not included in that sum.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through
`SwaptionVolatilityCurveJerkOptions`. The default bump is 0.01;
it must be less than one third of every node volatility to keep all
stencil evaluations strictly positive.

Long-double accumulation is used for the finite-difference numerator
to reduce intermediate cancellation.

Public interface:

- `quant/swaption_volatility_curve_jerk.hpp`
- `SwaptionVolatilityCurveJerkOptions`
- `SwaptionVolatilityCurveJerkResult`
- `swaption_volatility_curve_jerk(...)`

Build and run:

```bash
cmake --build build -j2
./build/swaption_volatility_curve_jerk
Unit tests cover direct finite-difference consistency, original
node ordering, Black and Bachelier conventions, payer and receiver
swaptions, custom bumps, and invalid curves and bump sizes.

## Swaption Volatility-Curve Cross-Vomma Analytics

The project calculates the full normalized Hessian of swaption price
with respect to implied-volatility curve nodes. Its diagonal entries
represent key-rate vommas, while its off-diagonal entries represent
mixed cross-vommas:

\[
C_{ij}
=
\frac{1}{V_0}
\frac{\partial^2 V}{\partial \sigma_i\,\partial \sigma_j},
\]

where \(V_0\) is the base swaption price and \(\sigma_i\) and
\(\sigma_j\) are volatility-curve node values.

For distinct nodes, the mixed derivative is approximated using
a four-point central finite-difference stencil:

\[
\frac{\partial^2 V}{\partial \sigma_i\,\partial \sigma_j}
\approx
\frac{
V_{++}-V_{+-}-V_{-+}+V_{--}}
{4h^2}.
\]

The diagonal uses the standard three-point central second derivative.
The resulting Hessian is symmetric and is returned in the original
input-node order.

The normalized parallel vomma is calculated as the sum of all
entries of the Hessian:

\[
\operatorname{Vomma}_{\mathrm{parallel}}
=
\sum_i\sum_j C_{ij}.
\]

The volatility curve uses linear interpolation between maturity
nodes and flat extrapolation outside the node range. The swaption's
expiry determines the interpolated volatility used for pricing.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through
`SwaptionVolatilityCurveCrossVommaOptions`.

Public interface:

- `quant/swaption_volatility_curve_cross_vomma.hpp`
- `SwaptionVolatilityCurveCrossVommaOptions`
- `SwaptionVolatilityCurveCrossVommaResult`
- `swaption_volatility_curve_cross_vomma(...)`

Build and run:

```bash
cmake --build build -j2
./build/swaption_volatility_curve_cross_vomma
```
Unit tests cover mixed finite-difference consistency, Hessian symmetry,
the parallel-vomma identity, diagonal consistency with key-rate vomma,
original node ordering, Black and Bachelier conventions, payer and
receiver swaptions, custom bumps, and invalid inputs.

## Swaption Volatility-Curve Cross-Ultima Analytics

The project calculates the full normalized third-order sensitivity
tensor of swaption price with respect to implied-volatility curve
nodes. The tensor includes diagonal key-rate ultimas, repeated-index
mixed ultimas, and three-distinct-node cross-ultimas:

\[
U_{ijk}
=
\frac{1}{V_0}
\frac{\partial^3 V}
{\partial \sigma_i\,\partial \sigma_j\,\partial \sigma_k},
\]

where \(V_0\) is the base swaption price and
\(\sigma_i,\sigma_j,\sigma_k\) are volatility-curve node values.

The diagonal third derivative is approximated using a five-point
central finite-difference stencil:

\[
\frac{\partial^3 V}{\partial \sigma_i^3}
\approx
\frac{
V_{+2}-2V_{+1}+2V_{-1}-V_{-2}
}{2h^3}.
\]

For two identical indices and one distinct index, a six-point
mixed stencil is used. For three distinct indices, the mixed
third derivative is calculated using an eight-point central
finite-difference stencil.

The resulting third-order tensor is symmetric under all index
permutations and is returned in the original input-node order.

The normalized parallel ultima is calculated as the sum of all
tensor entries:

\[
\operatorname{Ultima}_{\mathrm{parallel}}
=
\sum_i\sum_j\sum_k U_{ijk}.
\]

The volatility curve uses linear interpolation between maturity
nodes and flat extrapolation outside the node range. The swaption's
expiry determines the interpolated volatility used for pricing.
Consequently, only the volatility nodes influencing that
interpolation contribute nonzero sensitivities.

Both Black lognormal and Bachelier normal volatility conventions,
and payer and receiver swaptions, are supported. The volatility
bump is configurable through
`SwaptionVolatilityCurveCrossUltimaOptions`. The default bump
size is \(10^{-3}\), and validation ensures that twice the bump
is smaller than every curve-node volatility.

The dense output tensor requires \(O(n^3)\) storage and
initialization for \(n\) volatility-curve nodes. However, pricing
calculations are restricted to the one or two nodes influencing the
swaption's interpolated volatility.

Public interface:

- `quant/swaption_volatility_curve_cross_ultima.hpp`
- `SwaptionVolatilityCurveCrossUltimaOptions`
- `SwaptionVolatilityCurveCrossUltimaResult`
- `swaption_volatility_curve_cross_ultima(...)`

Build and run:

```bash
cmake --build build -j2
./build/swaption_volatility_curve_cross_ultima
```

Unit tests cover diagonal and mixed finite-difference consistency,
tensor symmetry, the parallel-ultima identity, direct parallel-bump
consistency, original node ordering, Black and Bachelier conventions,
payer and receiver swaptions, custom bumps, and invalid inputs.

## Swaption Volatility-Curve Cross-Ultima Numerical Stability

The cross-ultima implementation is evaluated over a range of finite-
difference bump sizes to expose the trade-off between truncation error
and floating-point cancellation.

The convergence example compares the full volatility-curve tensor
against an independently repriced scalar-volatility reference.

For a single swaption whose expiry volatility is obtained by linear
interpolation,

\[
\sigma_{\mathrm{eff}}=\sum_i w_i\sigma_i,
\]

the chain rule gives

\[
\frac{1}{V_0}
\frac{\partial^3 V}
{\partial\sigma_i\partial\sigma_j\partial\sigma_k}
=
w_iw_jw_k
\frac{1}{V_0}
\frac{\partial^3 V}
{\partial\sigma_{\mathrm{eff}}^3}.
\]

Only the interpolation nodes have nonzero sensitivities. For an expiry
exactly halfway between two nodes, all four unique active tensor
components are one eighth of the scalar third derivative.

The parallel ultima equals the sum of the complete tensor, and therefore
recovers the scalar-volatility parallel sensitivity.

Run the convergence analysis with:

```bash
./build/swaption_volatility_curve_cross_ultima_convergence
```


## Swaption Volatility-Curve Cross-Ultima Performance

The cross-ultima implementation was optimized to avoid recalculating
the volatility-curve interpolation and copying and sorting the entire
curve for every finite-difference price evaluation.

For a single swaption, linear interpolation or flat extrapolation
means that only one or two volatility nodes can influence its price.
The implementation therefore calculates only the active diagonal and
repeated-index tensor components. All inactive components remain zero.

The number of theoretical pricing evaluations is consequently constant
with respect to the number of volatility-curve nodes:

- One base-price evaluation.
- Two diagonal four-point stencils for an interior interpolation.
- Two six-point repeated-index stencils.

This gives 21 theoretical price evaluations for a two-node interpolation,
compared with the original implementation's cubic growth in the number
of nodes. These counts describe the finite-difference stencil structure;
they are not instrumented runtime counters.

Benchmark methodology:

- One warm-up run followed by three measured runs.
- Median measured runtime reported.
- Curve sizes of 5, 10, 20, 40, and 80 nodes.
- Expiry of 1.5 years, between the first two volatility nodes.
- Dense tensor memory reported separately.

Representative benchmark results:

| Nodes | Baseline evaluations | Optimized evaluations | Median runtime (ms) |
|------:|---------------------:|----------------------:|--------------------:|
| 5     | 221                  | 21                    | 0.0198 |
| 10    | 1,541                | 21                    | 0.0222 |
| 20    | 11,481               | 21                    | 0.0182 |
| 40    | 88,561               | 21                    | 0.2378 |
| 80    | 695,521              | 21                    | 2.3280 |

At 80 nodes, the measured runtime decreased from approximately
1112.13 ms before optimization to 2.3280 ms afterward, a speedup of
approximately 478 times.

The remaining growth in runtime is primarily associated with allocating
and initializing the dense \(n^3\) output tensor. The pricing work
itself is independent of the total curve size for a fixed interpolation
support.

The tests additionally verify unequal interpolation weights and
flat extrapolation, including the zero sensitivities of inactive nodes.

Run the benchmark with:

```bash
./build/swaption_volatility_curve_cross_ultima_benchmark
```

## Swaption Volatility-Curve Cross-Ultima Sparse Representation

The cross-ultima analytics also provide a sparse result interface
that stores only unique nonzero tensor components.

For a single swaption, the expiry volatility depends on at most two
nodes of the piecewise-linear volatility curve. Consequently, the
third-order sensitivity tensor has at most four unique nonzero
components when two interpolation nodes are active:

- One diagonal component for each active node.
- Two mixed components with repeated indices.

When only one node is active, as with flat extrapolation or an exact
node maturity, only one diagonal component is stored.

The sparse representation uses canonical index triples
\((i,j,k)\), with \(i \leq j \leq k\). Each stored component represents
all symmetric permutations of its indices. Unstored components are
implicitly zero.

The `get(i,j,k)` accessor retrieves a component regardless of index
ordering and returns zero for components that are not stored.
Indices always refer to the original volatility-curve input order.

The sparse parallel ultima is calculated directly from the active
components. The sparse and dense interfaces produce numerically
equivalent prices and sensitivities.

Public sparse interface:

- `SwaptionVolatilityCurveCrossUltimaComponent`
- `SwaptionVolatilityCurveCrossUltimaSparseResult`
- `swaption_volatility_curve_cross_ultima_sparse(...)`

The existing `swaption_volatility_curve_cross_ultima(...)` dense
interface remains available and backward compatible. It expands the
sparse calculation into the full symmetric \(n \times n \times n\)
tensor when that representation is required.

The sparse result stores at most four components for this single-
swaption interpolation problem, avoiding the dense tensor's
\(O(n^3)\) storage and initialization cost.

Sparse API guarantees:

- Components use canonical indices \(i \leq j \leq k\), with indices
  referring to the original volatility-curve input order.
- Symmetric permutations are resolved by the sparse result's `get(i, j, k)`
  accessor; absent components return zero.
- With piecewise-linear interpolation, at most four components are stored
  for a single swaption. Exact-node and flat-extrapolation cases store
  one component.
- Sparse component storage is independent of the total number of
  volatility-curve nodes for this single-swaption calculation.
- The dense interface remains available when a full tensor is required.

## Sparse Versus Dense Cross-Ultima Benchmark

A dedicated benchmark compares the sparse and dense cross-ultima
interfaces using identical market data, volatility curves, and
finite-difference settings. It evaluates three interpolation scenarios:

1. Interior interpolation: expiry of 1.5 years, strictly between the
   first two volatility nodes.
2. Exact volatility node: expiry of 2.0 years, matching a curve node.
3. Flat extrapolation: expiry of 12.0 years, beyond the final curve node.

Benchmark methodology:

- One warm-up run followed by five measured runs per implementation.
- Median runtime reported.
- Curve sizes of 5, 10, 20, 40, 80, 120, and 160 nodes.
- Numerical agreement checked across every dense tensor entry and
  the corresponding sparse lookup outside the timed sections.
- Memory estimates include numerical payload and nested vector
  element objects, but exclude allocator bookkeeping.

### Interior interpolation

Four unique sparse components are stored for every tested curve size.

| Nodes | Sparse components | Sparse runtime (ms) | Dense runtime (ms) | Speedup | Sparse bytes | Dense bytes |
|------:|------------------:|--------------------:|-------------------:|--------:|-------------:|------------:|
| 5     | 4 | 0.06504 | 0.06738 | 1.04x | 128 | 1,720 |
| 10    | 4 | 0.07036 | 0.08035 | 1.14x | 128 | 10,640 |
| 20    | 4 | 0.05983 | 0.10178 | 1.70x | 128 | 74,080 |
| 40    | 4 | 0.06696 | 0.63898 | 9.54x | 128 | 551,360 |
| 80    | 4 | 0.02724 | 2.01927 | 74.13x | 128 | 4,251,520 |
| 120   | 4 | 0.02673 | 6.48734 | 242.68x | 128 | 14,172,480 |
| 160   | 4 | 0.02767 | 15.17494 | 548.47x | 128 | 33,386,240 |

### Exact volatility node

Only one sparse component is required because the expiry coincides
with a volatility-curve node.

| Nodes | Sparse components | Sparse runtime (ms) | Dense runtime (ms) | Speedup | Sparse bytes | Dense bytes |
|------:|------------------:|--------------------:|-------------------:|--------:|-------------:|------------:|
| 5     | 1 | 0.00387 | 0.00480 | 1.24x | 32 | 1,720 |
| 10    | 1 | 0.00400 | 0.00708 | 1.77x | 32 | 10,640 |
| 20    | 1 | 0.00421 | 0.01597 | 3.79x | 32 | 74,080 |
| 40    | 1 | 0.01065 | 0.19981 | 18.76x | 32 | 551,360 |
| 80    | 1 | 0.01013 | 1.89994 | 187.57x | 32 | 4,251,520 |
| 120   | 1 | 0.01306 | 6.40590 | 490.38x | 32 | 14,172,480 |
| 160   | 1 | 0.01589 | 15.08485 | 949.27x | 32 | 33,386,240 |

### Flat extrapolation

Only one sparse component is required when the expiry lies beyond
the final volatility node and flat extrapolation applies.

| Nodes | Sparse components | Sparse runtime (ms) | Dense runtime (ms) | Speedup | Sparse bytes | Dense bytes |
|------:|------------------:|--------------------:|-------------------:|--------:|-------------:|------------:|
| 5     | 1 | 0.01581 | 0.01872 | 1.18x | 32 | 1,720 |
| 10    | 1 | 0.01741 | 0.02769 | 1.59x | 32 | 10,640 |
| 20    | 1 | 0.01721 | 0.05656 | 3.29x | 32 | 74,080 |
| 40    | 1 | 0.01775 | 0.29193 | 16.45x | 32 | 551,360 |
| 80    | 1 | 0.01173 | 1.93218 | 164.76x | 32 | 4,251,520 |
| 120   | 1 | 0.01267 | 6.53250 | 515.67x | 32 | 14,172,480 |
| 160   | 1 | 0.01396 | 15.35341 | 1099.58x | 32 | 33,386,240 |

At 160 nodes, the measured sparse implementation is approximately:

- 548 times faster for interior interpolation.
- 949 times faster for an exact-node expiry.
- 1,100 times faster for flat extrapolation.

Sparse component storage remains bounded at 128 bytes for interior
interpolation and 32 bytes for the one-component cases. In contrast,
the estimated dense tensor storage reaches 33,386,240 bytes
(approximately 31.85 MiB).

The results demonstrate that sparse storage depends on the local
interpolation support rather than the total number of volatility-curve
nodes. The dense implementation incurs increasing allocation and
initialization costs associated with its cubic tensor.

These are measurements from a particular machine and build
configuration, not universal performance guarantees. Runtime results
can vary with compiler, optimization settings, and system load. Memory
estimates describe container storage rather than total process memory.

Run the benchmark with:

```bash
./build/swaption_volatility_curve_cross_ultima_sparse_benchmark
