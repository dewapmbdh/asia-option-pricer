#pragma once

#include <istream>
#include <string>
#include <vector>

#include "qpricer/Markets.hpp"
#include "qpricer/Option.hpp"

namespace qpricer {

/// One listed stock and the inputs needed to price options on it.
struct Stock {
    std::string ticker;
    std::string name;
    std::string market;  ///< market code, see Markets.hpp
    double spot = 0.0;   ///< in the market's local currency
    double vol = 0.0;    ///< annualized volatility, e.g. 0.25
    double dividend = 0.0;  ///< continuous dividend yield, e.g. 0.03

    /// Build an option spec on this stock using its market's risk-free rate.
    /// `moneyness` is strike / spot (1.0 = at the money).
    OptionSpec option(OptionType type, ExerciseStyle style, double maturity,
                      double moneyness = 1.0) const;
};

/// Parse CSV with header: ticker,name,market,spot,vol,dividend
/// Lines starting with '#' and blank lines are ignored. Throws
/// std::runtime_error with the line number on malformed input.
std::vector<Stock> parse_stocks_csv(std::istream& in);

/// Convenience wrapper that opens `path`.
std::vector<Stock> load_stocks_csv(const std::string& path);

}  // namespace qpricer
