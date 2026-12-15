#include "qpricer/MonteCarlo.hpp"

#include <cmath>
#include <random>
#include <stdexcept>

namespace qpricer {

MonteCarlo::MonteCarlo(long paths, std::uint64_t seed, bool antithetic)
    : paths_(paths), seed_(seed), antithetic_(antithetic) {
    if (paths_ < 2) throw std::invalid_argument("paths must be >= 2");
}

MCResult MonteCarlo::price(const OptionSpec& o) const {
    o.validate();
    if (o.style != ExerciseStyle::European)
        throw std::invalid_argument("MonteCarlo supports European exercise only");

    std::mt19937_64 rng(seed_);
    std::normal_distribution<double> z(0.0, 1.0);

    const double drift = (o.rate - o.dividend - 0.5 * o.vol * o.vol) * o.maturity;
    const double diffusion = o.vol * std::sqrt(o.maturity);
    const double disc = std::exp(-o.rate * o.maturity);

    auto terminal_payoff = [&](double eps) {
        const double st = o.spot * std::exp(drift + diffusion * eps);
        return payoff(o.type, st, o.strike);
    };

    // Each "sample" is one path, or the average of an antithetic pair, so
    // samples are i.i.d. and the standard error is computed correctly.
    const long samples = antithetic_ ? paths_ / 2 : paths_;
    double sum = 0.0, sum_sq = 0.0;
    for (long i = 0; i < samples; ++i) {
        const double eps = z(rng);
        const double x = antithetic_ ? 0.5 * (terminal_payoff(eps) + terminal_payoff(-eps))
                                     : terminal_payoff(eps);
        sum += x;
        sum_sq += x * x;
    }

    const double mean = sum / samples;
    const double var = (sum_sq - samples * mean * mean) / (samples - 1);

    MCResult r;
    r.price = disc * mean;
    r.std_error = disc * std::sqrt(var / samples);
    r.paths = antithetic_ ? samples * 2 : samples;
    return r;
}

}  // namespace qpricer
