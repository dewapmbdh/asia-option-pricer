#pragma once

#include "qpricer/Option.hpp"

namespace qpricer {

/// Sensitivities of the option price.
struct Greeks {
    double delta = 0.0;  ///< dV/dS
    double gamma = 0.0;  ///< d2V/dS2
    double vega = 0.0;   ///< dV/dsigma (per 1.00 change in vol)
    double theta = 0.0;  ///< dV/dt (per year, calendar time passing)
    double rho = 0.0;    ///< dV/dr (per 1.00 change in rate)
};

/// Closed-form Black-Scholes-Merton pricing for European options.
class BlackScholes {
public:
    /// Standard normal CDF and PDF.
    static double norm_cdf(double x);
    static double norm_pdf(double x);

    static double price(const OptionSpec& opt);
    static Greeks greeks(const OptionSpec& opt);

    /// Recover the volatility that reproduces `market_price`.
    /// Uses Newton-Raphson on vega with a bisection fallback, so it is
    /// robust even far from the money. Throws if the price violates
    /// no-arbitrage bounds.
    static double implied_vol(const OptionSpec& opt, double market_price,
                              double tol = 1e-8, int max_iter = 200);
};

}  // namespace qpricer
