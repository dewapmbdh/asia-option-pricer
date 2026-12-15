#include "qpricer/BlackScholes.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace qpricer {

namespace {
constexpr double kInvSqrt2Pi = 0.39894228040143267794;

struct D1D2 {
    double d1, d2;
};

D1D2 compute_d(const OptionSpec& o) {
    const double sqrtT = std::sqrt(o.maturity);
    const double d1 = (std::log(o.spot / o.strike) +
                       (o.rate - o.dividend + 0.5 * o.vol * o.vol) * o.maturity) /
                      (o.vol * sqrtT);
    return {d1, d1 - o.vol * sqrtT};
}
}  // namespace

double BlackScholes::norm_cdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }

double BlackScholes::norm_pdf(double x) { return kInvSqrt2Pi * std::exp(-0.5 * x * x); }

double BlackScholes::price(const OptionSpec& o) {
    o.validate();
    const auto [d1, d2] = compute_d(o);
    const double dfr = std::exp(-o.rate * o.maturity);
    const double dfq = std::exp(-o.dividend * o.maturity);

    if (o.type == OptionType::Call)
        return o.spot * dfq * norm_cdf(d1) - o.strike * dfr * norm_cdf(d2);
    return o.strike * dfr * norm_cdf(-d2) - o.spot * dfq * norm_cdf(-d1);
}

Greeks BlackScholes::greeks(const OptionSpec& o) {
    o.validate();
    const auto [d1, d2] = compute_d(o);
    const double sqrtT = std::sqrt(o.maturity);
    const double dfr = std::exp(-o.rate * o.maturity);
    const double dfq = std::exp(-o.dividend * o.maturity);
    const double pdf1 = norm_pdf(d1);

    Greeks g;
    g.gamma = dfq * pdf1 / (o.spot * o.vol * sqrtT);
    g.vega = o.spot * dfq * pdf1 * sqrtT;
    const double decay = -o.spot * dfq * pdf1 * o.vol / (2.0 * sqrtT);

    if (o.type == OptionType::Call) {
        g.delta = dfq * norm_cdf(d1);
        g.theta = decay - o.rate * o.strike * dfr * norm_cdf(d2) +
                  o.dividend * o.spot * dfq * norm_cdf(d1);
        g.rho = o.strike * o.maturity * dfr * norm_cdf(d2);
    } else {
        g.delta = -dfq * norm_cdf(-d1);
        g.theta = decay + o.rate * o.strike * dfr * norm_cdf(-d2) -
                  o.dividend * o.spot * dfq * norm_cdf(-d1);
        g.rho = -o.strike * o.maturity * dfr * norm_cdf(-d2);
    }
    return g;
}

double BlackScholes::implied_vol(const OptionSpec& opt, double market_price, double tol,
                                 int max_iter) {
    OptionSpec o = opt;
    o.vol = 0.2;
    o.validate();

    // No-arbitrage bounds for European options.
    const double dfr = std::exp(-o.rate * o.maturity);
    const double dfq = std::exp(-o.dividend * o.maturity);
    const double fwd_intrinsic = o.type == OptionType::Call
                                     ? std::max(0.0, o.spot * dfq - o.strike * dfr)
                                     : std::max(0.0, o.strike * dfr - o.spot * dfq);
    const double upper = o.type == OptionType::Call ? o.spot * dfq : o.strike * dfr;
    if (market_price < fwd_intrinsic - 1e-12 || market_price > upper + 1e-12)
        throw std::domain_error("market price violates no-arbitrage bounds");

    double lo = 1e-6, hi = 5.0;  // bracket: price is monotone increasing in vol
    double sigma = 0.2;

    for (int i = 0; i < max_iter; ++i) {
        o.vol = sigma;
        const double diff = price(o) - market_price;
        if (std::fabs(diff) < tol) return sigma;

        if (diff > 0.0) hi = sigma; else lo = sigma;

        const double vega = greeks(o).vega;
        double next = vega > 1e-10 ? sigma - diff / vega : -1.0;
        if (next <= lo || next >= hi) next = 0.5 * (lo + hi);  // fall back to bisection
        sigma = next;
    }
    throw std::runtime_error("implied_vol did not converge");
}

}  // namespace qpricer
