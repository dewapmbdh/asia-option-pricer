#pragma once

#include <cstdint>

#include "qpricer/Option.hpp"

namespace qpricer {

struct MCResult {
    double price = 0.0;
    double std_error = 0.0;  ///< standard error of the estimate
    long paths = 0;

    /// 95% confidence interval half-width.
    double ci95() const { return 1.96 * std_error; }
};

/// Monte Carlo pricer for European options under geometric Brownian motion.
/// Supports antithetic variates for variance reduction. Results are
/// reproducible for a given seed.
class MonteCarlo {
public:
    MonteCarlo(long paths = 200'000, std::uint64_t seed = 42, bool antithetic = true);

    MCResult price(const OptionSpec& opt) const;

private:
    long paths_;
    std::uint64_t seed_;
    bool antithetic_;
};

}  // namespace qpricer
