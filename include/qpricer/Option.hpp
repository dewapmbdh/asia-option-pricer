#pragma once

#include <stdexcept>
#include <string>

namespace qpricer {

enum class OptionType { Call, Put };
enum class ExerciseStyle { European, American };

/// Market and contract inputs for a vanilla option on a stock paying a
/// continuous dividend yield q.
struct OptionSpec {
    OptionType type = OptionType::Call;
    ExerciseStyle style = ExerciseStyle::European;
    double spot = 100.0;      ///< S, current underlying price
    double strike = 100.0;    ///< K
    double rate = 0.05;       ///< r, continuously compounded risk-free rate
    double dividend = 0.0;    ///< q, continuous dividend yield
    double vol = 0.20;        ///< sigma, annualized volatility
    double maturity = 1.0;    ///< T, years to expiry

    /// Throws std::invalid_argument if inputs are not economically sensible.
    void validate() const {
        if (spot <= 0.0) throw std::invalid_argument("spot must be > 0");
        if (strike <= 0.0) throw std::invalid_argument("strike must be > 0");
        if (vol <= 0.0) throw std::invalid_argument("vol must be > 0");
        if (maturity <= 0.0) throw std::invalid_argument("maturity must be > 0");
    }
};

/// Intrinsic (immediate-exercise) value.
inline double payoff(OptionType type, double spot, double strike) {
    return type == OptionType::Call ? (spot > strike ? spot - strike : 0.0)
                                    : (strike > spot ? strike - spot : 0.0);
}

inline std::string to_string(OptionType t) { return t == OptionType::Call ? "Call" : "Put"; }
inline std::string to_string(ExerciseStyle s) {
    return s == ExerciseStyle::European ? "European" : "American";
}

}  // namespace qpricer
