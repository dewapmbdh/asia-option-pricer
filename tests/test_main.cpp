// Minimal self-contained test runner (no external dependencies).

#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "qpricer/BinomialTree.hpp"
#include "qpricer/BlackScholes.hpp"
#include <sstream>

#include "qpricer/Markets.hpp"
#include "qpricer/MonteCarlo.hpp"
#include "qpricer/StockData.hpp"

#ifndef QPRICER_DATA_DIR
#define QPRICER_DATA_DIR "data"
#endif

using namespace qpricer;

namespace {

int g_failures = 0;

void check(bool cond, const std::string& what) {
    if (!cond) {
        ++g_failures;
        std::cerr << "    FAILED: " << what << "\n";
    }
}

void check_near(double a, double b, double tol, const std::string& what) {
    check(std::fabs(a - b) <= tol,
          what + " (got " + std::to_string(a) + ", expected " + std::to_string(b) + ")");
}

OptionSpec base(OptionType t = OptionType::Call) {
    OptionSpec o;
    o.type = t;
    o.spot = 100;
    o.strike = 100;
    o.rate = 0.05;
    o.vol = 0.2;
    o.maturity = 1.0;
    return o;
}

// --- tests -----------------------------------------------------------------

void test_bs_reference_values() {
    // Textbook value: S=K=100, r=5%, sigma=20%, T=1  -> C = 10.4506, P = 5.5735
    check_near(BlackScholes::price(base(OptionType::Call)), 10.450584, 1e-5, "BS call");
    check_near(BlackScholes::price(base(OptionType::Put)), 5.573526, 1e-5, "BS put");
}

void test_put_call_parity() {
    for (double k : {80.0, 100.0, 120.0}) {
        for (double q : {0.0, 0.03}) {
            OptionSpec c = base(OptionType::Call), p = base(OptionType::Put);
            c.strike = p.strike = k;
            c.dividend = p.dividend = q;
            const double lhs = BlackScholes::price(c) - BlackScholes::price(p);
            const double rhs = c.spot * std::exp(-q * c.maturity) - k * std::exp(-c.rate * c.maturity);
            check_near(lhs, rhs, 1e-10, "put-call parity K=" + std::to_string(k));
        }
    }
}

void test_greeks_vs_finite_differences() {
    for (auto t : {OptionType::Call, OptionType::Put}) {
        OptionSpec o = base(t);
        o.dividend = 0.02;
        const Greeks g = BlackScholes::greeks(o);
        const double h = 1e-4;
        auto bump = [&](double OptionSpec::*field, double dh) {
            OptionSpec x = o;
            x.*field += dh;
            return BlackScholes::price(x);
        };
        const double p0 = BlackScholes::price(o);
        check_near(g.delta, (bump(&OptionSpec::spot, h) - bump(&OptionSpec::spot, -h)) / (2 * h), 1e-6, "delta");
        check_near(g.gamma, (bump(&OptionSpec::spot, h) - 2 * p0 + bump(&OptionSpec::spot, -h)) / (h * h), 1e-4, "gamma");
        check_near(g.vega, (bump(&OptionSpec::vol, h) - bump(&OptionSpec::vol, -h)) / (2 * h), 1e-5, "vega");
        check_near(g.rho, (bump(&OptionSpec::rate, h) - bump(&OptionSpec::rate, -h)) / (2 * h), 1e-5, "rho");
        // theta = -dV/dT
        check_near(g.theta, -(bump(&OptionSpec::maturity, h) - bump(&OptionSpec::maturity, -h)) / (2 * h), 1e-5, "theta");
    }
}

void test_implied_vol_round_trip() {
    for (double k : {60.0, 90.0, 100.0, 130.0, 200.0}) {
        for (double sigma : {0.05, 0.2, 0.8}) {
            OptionSpec o = base(OptionType::Call);
            o.strike = k;
            o.vol = sigma;
            const double px = BlackScholes::price(o);
            // Skip cases with (almost) no time value: vega ~ 0, so vol is
            // not identifiable from the price.
            const double intrinsic = std::max(0.0, o.spot - k * std::exp(-o.rate * o.maturity));
            if (px - intrinsic < 1e-6) continue;
            check_near(BlackScholes::implied_vol(o, px), sigma, 1e-5,
                       "IV K=" + std::to_string(k) + " sigma=" + std::to_string(sigma));
        }
    }
}

void test_implied_vol_rejects_arbitrage() {
    bool threw = false;
    try {
        BlackScholes::implied_vol(base(), 150.0);  // call worth more than the stock
    } catch (const std::domain_error&) {
        threw = true;
    }
    check(threw, "IV rejects price above no-arbitrage upper bound");
}

void test_binomial_converges_to_bs() {
    for (auto t : {OptionType::Call, OptionType::Put}) {
        const OptionSpec o = base(t);
        check_near(BinomialTree(2000).price(o), BlackScholes::price(o), 2e-3, "binomial -> BS");
    }
}

void test_american_put_premium() {
    OptionSpec eu = base(OptionType::Put), am = eu;
    am.style = ExerciseStyle::American;
    const BinomialTree tree(1000);
    const double e = tree.price(eu), a = tree.price(am);
    check(a > e, "American put > European put");
    check_near(a, 6.0896, 2e-3, "American put reference value");
}

void test_american_call_no_dividend_equals_european() {
    // Without dividends, early exercise of a call is never optimal.
    OptionSpec eu = base(OptionType::Call), am = eu;
    am.style = ExerciseStyle::American;
    const BinomialTree tree(1000);
    check_near(tree.price(am), tree.price(eu), 1e-10, "American call == European call (q=0)");
}

void test_monte_carlo_within_ci() {
    for (auto t : {OptionType::Call, OptionType::Put}) {
        const OptionSpec o = base(t);
        const MCResult r = MonteCarlo(400'000, 7).price(o);
        check(std::fabs(r.price - BlackScholes::price(o)) < 4.0 * r.std_error,
              "MC within 4 standard errors of BS");
    }
}

void test_antithetic_reduces_variance() {
    const OptionSpec o = base();
    const double plain = MonteCarlo(200'000, 1, false).price(o).std_error;
    const double anti = MonteCarlo(200'000, 1, true).price(o).std_error;
    check(anti < plain, "antithetic variates reduce standard error");
}

void test_invalid_inputs_throw() {
    OptionSpec o = base();
    o.vol = -0.1;
    bool threw = false;
    try {
        BlackScholes::price(o);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "negative vol rejected");
}

void test_markets_lookup() {
    check(asia_markets().size() == 8, "eight Asian markets defined");
    check(find_market("id").currency == "IDR", "lookup is case-insensitive");
    check_near(find_market("KR").rate, 0.0325, 1e-12, "Korea rate");
    bool threw = false;
    try { find_market("US"); } catch (const std::out_of_range&) { threw = true; }
    check(threw, "unknown market rejected");
}

void test_csv_parsing() {
    std::istringstream in(
        "# comment\n"
        "ticker,name,market,spot,vol,dividend\n"
        "\n"
        "0700.HK, Tencent ,HK,500,0.32,0.008\n");
    const auto v = parse_stocks_csv(in);
    check(v.size() == 1, "one row parsed");
    check(v[0].name == "Tencent", "fields are trimmed");
    const auto o = v[0].option(OptionType::Call, ExerciseStyle::European, 0.25, 1.1);
    check_near(o.strike, 550.0, 1e-9, "strike from moneyness");
    check_near(o.rate, find_market("HK").rate, 1e-12, "rate taken from market");
}

void test_csv_rejects_bad_rows() {
    auto fails = [](const std::string& body) {
        std::istringstream in("ticker,name,market,spot,vol,dividend\n" + body);
        try { parse_stocks_csv(in); } catch (const std::runtime_error&) { return true; }
        return false;
    };
    check(fails("X,Y,ZZ,10,0.2,0\n"), "unknown market code");
    check(fails("X,Y,HK,abc,0.2,0\n"), "non-numeric spot");
    check(fails("X,Y,HK,10,0.2\n"), "missing field");
    check(fails("X,Y,HK,-5,0.2,0\n"), "negative spot");
}

void test_bundled_dataset() {
    const auto stocks = load_stocks_csv(std::string(QPRICER_DATA_DIR) + "/asia_stocks.csv");
    check(stocks.size() == 16, "16 sample stocks");
    for (const auto& m : asia_markets()) {
        int n = 0;
        for (const auto& s : stocks) n += (s.market == m.code);
        check(n == 2, "two stocks for " + m.code);
    }
    // Every stock prices cleanly and respects put-call parity.
    for (const auto& s : stocks) {
        const auto c = s.option(OptionType::Call, ExerciseStyle::European, 0.25);
        const auto p = s.option(OptionType::Put, ExerciseStyle::European, 0.25);
        const double lhs = BlackScholes::price(c) - BlackScholes::price(p);
        const double rhs = c.spot * std::exp(-c.dividend * c.maturity) - c.strike * std::exp(-c.rate * c.maturity);
        check(std::fabs(lhs - rhs) < 1e-8 * c.spot, "parity for " + s.ticker);
    }
}

}  // namespace

int main() {
    const std::vector<std::pair<std::string, std::function<void()>>> tests = {
        {"Black-Scholes reference values", test_bs_reference_values},
        {"Put-call parity", test_put_call_parity},
        {"Greeks vs finite differences", test_greeks_vs_finite_differences},
        {"Implied vol round trip", test_implied_vol_round_trip},
        {"Implied vol rejects arbitrage", test_implied_vol_rejects_arbitrage},
        {"Binomial converges to BS", test_binomial_converges_to_bs},
        {"American put premium", test_american_put_premium},
        {"American call (q=0) equals European", test_american_call_no_dividend_equals_european},
        {"Monte Carlo within CI", test_monte_carlo_within_ci},
        {"Antithetic variance reduction", test_antithetic_reduces_variance},
        {"Invalid inputs throw", test_invalid_inputs_throw},
        {"Market lookup", test_markets_lookup},
        {"CSV parsing", test_csv_parsing},
        {"CSV rejects bad rows", test_csv_rejects_bad_rows},
        {"Bundled Asia dataset", test_bundled_dataset},
    };

    for (const auto& [name, fn] : tests) {
        const int before = g_failures;
        try {
            fn();
        } catch (const std::exception& e) {
            ++g_failures;
            std::cerr << "    EXCEPTION: " << e.what() << "\n";
        }
        std::cout << (g_failures == before ? "[PASS] " : "[FAIL] ") << name << "\n";
    }
    std::cout << "\n" << (g_failures == 0 ? "All tests passed." : "Some tests FAILED.") << "\n";
    return g_failures == 0 ? 0 : 1;
}
