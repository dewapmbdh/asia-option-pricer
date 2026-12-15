#pragma once

#include <string>
#include <vector>

namespace qpricer {

/// An equity market and the risk-free rate used to price options on it.
///
/// The rate is the market's policy/benchmark rate, used as a simple proxy for
/// the risk-free rate. A production system would instead use a term rate
/// matching the option's maturity (e.g. a government T-bill or OIS curve).
struct Market {
    std::string code;       ///< short code used in data files, e.g. "HK"
    std::string country;
    std::string exchange;
    std::string currency;   ///< ISO 4217 code
    double rate;            ///< continuously compounded approximation of the benchmark rate
    std::string rate_name;  ///< what the rate is, e.g. "BI-Rate"
    std::string as_of;      ///< date the rate was last checked or set
};

/// The built-in Southeast Asian and North Asian markets.
const std::vector<Market>& asia_markets();

/// Look up a market by code (case-insensitive). Throws std::out_of_range.
const Market& find_market(const std::string& code);

}  // namespace qpricer
