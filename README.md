# Asia Equity Option Pricer (C++17)

[![CI](https://github.com/dewapmbdh/asia-option-pricer/actions/workflows/ci.yml/badge.svg)](https://github.com/dewapmbdh/asia-option-pricer/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![Markets](https://img.shields.io/badge/markets-SG%20%7C%20MY%20%7C%20TH%20%7C%20ID%20%7C%20PH%20%7C%20VN%20%7C%20HK%20%7C%20KR-orange.svg)
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

A small, dependency-free C++ library that prices options on stocks in **Singapore, Malaysia, Thailand, Indonesia, the Philippines, Vietnam, Hong Kong and South Korea**, each with its own currency and central-bank interest rate. Every option is priced three ways, and the results are checked against each other:

| Method | Exercise | What it shows |
|---|---|---|
| **Black-Scholes-Merton** (closed form) | European | Prices, all five Greeks, implied volatility |
| **Cox-Ross-Rubinstein binomial tree** | European & American | Early-exercise premium, O(1/N) convergence |
| **Monte Carlo** (GBM) | European | Antithetic variance reduction, standard errors and confidence intervals |

Supports calls and puts with a continuous dividend yield `q`.

> **Note on "European" and "American":** these are option *exercise styles*, not regions. A **European** option can only be exercised on its expiry date; an **American** option can be exercised on any day up to expiry. Both styles are traded worldwide, including in Asia, so the pricer supports both for every market.

📄 **Full write-up with derivations:** [`docs/README.pdf`](docs/README.pdf) (LaTeX source: [`docs/README.tex`](docs/README.tex))

## Asian markets

| Code | Market | Exchange | Currency | Rate *r* | Benchmark (as of) |
|---|---|---|---|---|---|
| SG | Singapore | SGX | SGD | 1.39% | 3M compounded SORA (2 Dec 2026) |
| MY | Malaysia | Bursa Malaysia | MYR | 2.75% | Overnight Policy Rate (3 Sep 2026) |
| TH | Thailand | SET | THB | 1.00% | BOT policy rate (28 Oct 2026) |
| ID | Indonesia | IDX | IDR | 6.00% | BI-Rate (18 Nov 2026) |
| PH | Philippines | PSE | PHP | 5.50% | BSP overnight RRP rate (22 Oct 2026) |
| VN | Vietnam | HOSE | VND | 4.50% | SBV refinancing rate (mid-2026) |
| HK | Hong Kong | HKEX | HKD | 4.50% | HKMA Base Rate (10 Dec 2026) |
| KR | South Korea | KRX | KRW | 3.25% | BOK Base Rate (26 Nov 2026) |

Rates live in [`src/Markets.cpp`](src/Markets.cpp). Policy rates are used as a simple stand-in for the risk-free rate; update them after each central-bank meeting.

Stock inputs are in [`data/asia_stocks.csv`](data/asia_stocks.csv), two stocks per market (DBS, Singtel, Maybank, Public Bank, PTT, CP All, BCA, Telkom Indonesia, BDO, Ayala Land, Vietcombank, FPT, Tencent, HSBC, Samsung Electronics, SK hynix).

> ⚠️ **The spot prices, volatilities and dividend yields in the CSV are illustrative placeholders, not live quotes.** Replace them with current data before relying on any number.

```bash
./build/asia_report                              # all markets, 3-month at-the-money
./build/asia_report --market ID --maturity 0.5   # Indonesia only, 6-month options
./build/asia_report --moneyness 1.1              # strikes 10% above spot
./build/asia_report --markets                    # list markets and rates
```

```
== Indonesia (Indonesia Stock Exchange (IDX))  IDR, r = 6.00% BI-Rate
Ticker     Name                              Spot        Call    Put (EU)    Put (AM)   Delta     Vol
BBCA.JK    Bank Central Asia                 9000         478         411         417   0.545     25%
TLKM.JK    Telkom Indonesia                  3000         177         177         177   0.522     30%

== Hong Kong (Hong Kong Exchanges (HKEX))  HKD, r = 4.50% HKMA Base Rate
Ticker     Name                              Spot        Call    Put (EU)    Put (AM)   Delta     Vol
0700.HK    Tencent Holdings                500.00       34.02       29.43       29.78   0.554     32%
0005.HK    HSBC Holdings                    95.00        4.00        4.23        4.23   0.506     22%
```

## Outcomes

Pricing 3-month at-the-money options on all 16 stocks shows three things (full table and explanation in [`docs/README.pdf`](docs/README.pdf)):

![Call/put price ratio against r minus q for 16 Asian stocks](docs/img/carry_vs_call_put.png)

![Early-exercise premium of American puts by stock](docs/img/early_exercise_premium.png)

1. **The rate minus the dividend yield decides whether calls or puts cost more.** At the money, put-call parity gives $C - P \approx S(r-q)T$. In low-rate, high-dividend Singapore, Malaysia and Thailand, calls cost 75–93% as much as puts; in high-rate Indonesia, the Philippines and Vietnam, they cost 112–117%.
2. **Early exercise of a put gains value as the rate rises above the dividend yield.** Where dividends clearly exceed the rate (DBS, Maybank, PTT), the American and European puts are worth exactly the same. The premium appears at $r = q$ (Telkom, 0.27%) and reaches 1–1.4% of the put's value where $r$ is 3–4 points above $q$ (BCA, BDO, Vietcombank, Tencent). Hong Kong shows it best: under the same 4.5% rate, HSBC (5.5% dividend) has almost none and Tencent (0.8%) has 1.25%.
3. **Volatility drives the cost of protection.** A 3-month at-the-money call costs 2.4% of the share price for Maybank (14% vol) and 9.8% for SK hynix (48% vol), close to the rule of thumb $C \approx 0.4\,S\,\sigma\sqrt{T}$.

Because the inputs are illustrative, the exact percentages aren't market prices. Findings 1 and 2 depend on how *r* compares with *q*, so they hold with real data too.

### How the charts are made

The charts are generated by code, in two steps:

1. **C++ computes the numbers.** [`apps/chart_data.cpp`](apps/chart_data.cpp) prices every option with the library and writes the results to CSV files in `results/`.
2. **Python draws the charts.** [`scripts/make_charts.py`](scripts/make_charts.py) reads those CSVs and saves the PNGs in `docs/img/` with matplotlib.

To regenerate them, for example after updating `data/asia_stocks.csv` with real prices:

```bash
cmake --build build                        # build the C++ programs
./build/chart_data results                 # C++: write results/*.csv
pip3 install -r scripts/requirements.txt   # once: install matplotlib
python3 scripts/make_charts.py             # Python: draw docs/img/*.png
```

### Rate sources
- [MAS SORA data](https://www.mas.gov.sg/monetary-policy/sora) · [Bank Negara Malaysia MPS, Sep 2026](https://www.bnm.gov.my/en/-/monetary-policy-statement-03092026) · [Bank of Thailand MPC 5/2026](https://www.bot.or.th/en/news-and-media/news/mpc/news-20261028-5FWvBPSf.html)
- [Bank Indonesia, Nov 2026](https://www.bi.go.id/en/iru/highlight-news/Pages/BI-Rate-Raised-25-bps-to-6.00-percent-Strengthening-Stability,-Supporting-Economic-Growth.aspx) · [BSP hike, Oct 2026 (Interaksyon)](https://interaksyon.philstar.com/trends-spotlights/2026/10/23/320914/bsp-larger-than-expected-50-bps-hike-inflation/) · [State Bank of Vietnam (Trading Economics)](https://tradingeconomics.com/vietnam/interest-rate)
- [HKMA Base Rate, 10 Dec 2026](https://www.hkma.gov.hk/eng/news-and-media/press-releases/2026/12/20261210-3/) · [Bank of Korea hike, 26 Nov 2026 (Central Banking)](https://www.centralbanking.com/node/7978076)

## The math

**Model.** Under the risk-neutral measure the stock follows geometric Brownian motion:

$$dS_t = (r - q)\,S_t\,dt + \sigma S_t\,dW_t$$

**Black-Scholes-Merton.**

$$C = S e^{-qT} N(d_1) - K e^{-rT} N(d_2), \qquad P = K e^{-rT} N(-d_2) - S e^{-qT} N(-d_1)$$

$$d_1 = \frac{\ln(S/K) + (r - q + \tfrac{1}{2}\sigma^2)T}{\sigma\sqrt{T}}, \qquad d_2 = d_1 - \sigma\sqrt{T}$$

**Binomial tree (CRR).** With $\Delta t = T/N$:

$$u = e^{\sigma\sqrt{\Delta t}}, \quad d = \frac{1}{u}, \quad p = \frac{e^{(r-q)\Delta t} - d}{u - d}, \quad V_{i,j} = \max\Big(e^{-r\Delta t}\big[p\,V_{i+1,j+1} + (1-p)\,V_{i+1,j}\big],\ h(S_{i,j})\Big)$$

The max with the intrinsic value $h(S_{i,j})$ applies only to American options.

**Monte Carlo with antithetic variates.**

$$\hat V = e^{-rT}\,\frac{1}{M}\sum_{i=1}^{M} \frac{h\big(S_T(Z_i)\big) + h\big(S_T(-Z_i)\big)}{2}, \qquad S_T(Z) = S_0\, e^{(r - q - \sigma^2/2)T + \sigma\sqrt{T} Z}$$

**Implied volatility.** Newton-Raphson, falling back to bisection when a step leaves the bracket:

$$\sigma_{n+1} = \sigma_n - \frac{V_{\mathrm{BS}}(\sigma_n) - V_{\mathrm{mkt}}}{\mathcal{V}(\sigma_n)}$$

## Build and run

Requires CMake ≥ 3.14 and a C++17 compiler (GCC, Clang or MSVC).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure   # run the test suite
./build/pricer                                # demo with default inputs
./build/pricer 100 105 0.05 0.25 0.5 0.01     # S K r sigma T [q]
./build/asia_report                           # Asian stocks report
```

## Sample output (reference option)

```
== Pricing ===========================================
Call (European)
  Black-Scholes :  10.450584
  Binomial 1000 :  10.448584   (err -2.00e-03)
  Monte Carlo   :  10.459024   +/- 0.028919 (95% CI, 500000 paths)
  Greeks: delta=0.636831 gamma=0.018762 vega=37.524035 theta=-6.414028 rho=53.232482

== American vs European put ==========================
  European 5.572526  American 6.089990  early-exercise premium 0.517464

== Binomial convergence (European call) ==============
   steps        price        |error|
      10    10.253409  1.972e-01
     100    10.430612  1.997e-02
    1000    10.448584  1.999e-03
    5000    10.450184  3.999e-04
```

The tree error falls roughly 10x for every 10x more steps, which is the expected first-order convergence of CRR:

![Binomial tree error against number of steps, log-log](docs/img/binomial_convergence.png)

## Project layout

```
include/qpricer/   public headers (Option, BlackScholes, BinomialTree, MonteCarlo, Markets, StockData)
src/               implementations
apps/main.cpp      single-option demo
apps/asia_report.cpp  prices options on every stock in the CSV, grouped by market
apps/chart_data.cpp   writes the numbers behind the charts to results/*.csv
scripts/make_charts.py  draws the charts in docs/img/ from those CSVs (Python, matplotlib)
data/              sample Asian stock inputs (asia_stocks.csv)
tests/             self-contained test suite (no framework needed)
docs/              LaTeX write-up (README.tex), compiled PDF and charts (img/)
.github/workflows  CI: build + test on Linux, macOS and Windows
```

## Design notes

- **Implied volatility** uses Newton-Raphson on vega, with a bisection fallback that keeps the guess inside a shrinking bracket. Newton alone can overshoot badly for deep in- or out-of-the-money options where vega is tiny. Prices outside the no-arbitrage bounds are rejected with `std::domain_error`.
- **Binomial tree** rolls a single `std::vector` backwards, so memory is O(N) rather than O(N²). American exercise compares continuation value with intrinsic value at every node.
- **Monte Carlo** treats each antithetic pair `(Z, -Z)` as one sample when computing variance. Treating the two legs as independent would understate the standard error.
- **Reproducibility:** the Monte Carlo pricer takes an explicit seed (`std::mt19937_64`).
- **Input validation:** invalid specs (non-positive spot, strike, vol or maturity) throw `std::invalid_argument`.

## Tests

The suite checks the pricers against theory and against each other:

- Black-Scholes matches textbook reference values (C = 10.4506, P = 5.5735)
- Put-call parity holds to 1e-10 across strikes and dividend yields
- Analytic Greeks match central finite differences
- Implied vol recovers the input vol across strikes and vol levels
- The binomial price converges to Black-Scholes
- American put > European put; American call = European call when q = 0
- Monte Carlo lands within 4 standard errors of Black-Scholes
- Antithetic variates lower the standard error
- Market lookup works, the CSV parser rejects malformed rows, and every bundled Asian stock satisfies put-call parity

## Possible extensions

- Barrier or Asian options with path-dependent Monte Carlo
- Longstaff-Schwartz least-squares Monte Carlo for American options
- Crank-Nicolson finite-difference PDE solver
- Fitting an implied volatility surface from market quotes

## References

- MIT OpenCourseWare, [18.S096 Topics in Mathematics with Applications in Finance](https://ocw.mit.edu/courses/18-s096-topics-in-mathematics-with-applications-in-finance-fall-2013/) (Fall 2013): background on stochastic processes, Black-Scholes and option pricing.
- J. C. Hull, *Options, Futures, and Other Derivatives*, Pearson: Black-Scholes-Merton, binomial trees, the Greeks.
- F. Black and M. Scholes (1973), "The Pricing of Options and Corporate Liabilities", *Journal of Political Economy* 81(3), 637–654.
- R. C. Merton (1973), "Theory of Rational Option Pricing", *Bell Journal of Economics and Management Science* 4(1), 141–183.
- J. C. Cox, S. A. Ross and M. Rubinstein (1979), "Option Pricing: A Simplified Approach", *Journal of Financial Economics* 7(3), 229–263.
- P. Glasserman, *Monte Carlo Methods in Financial Engineering*, Springer, 2003: Monte Carlo pricing and antithetic variates.
- Central-bank rate sources are listed under [Rate sources](#rate-sources).

## Author

**Dewa Pambudhi**

## License

MIT
