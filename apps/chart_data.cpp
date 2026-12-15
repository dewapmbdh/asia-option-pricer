// Compute the numbers behind the README charts and write them as CSV files.
// The plotting itself is done by scripts/make_charts.py.
//
// Usage: chart_data [OUTPUT_DIR]      (default: results/)
//
// Writes:
//   OUTPUT_DIR/asia_options.csv   per-stock 3-month ATM call/put prices and
//                                 early-exercise premium
//   OUTPUT_DIR/convergence.csv    binomial error against number of steps

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "qpricer/BinomialTree.hpp"
#include "qpricer/BlackScholes.hpp"
#include "qpricer/StockData.hpp"

#ifndef QPRICER_DATA_DIR
#define QPRICER_DATA_DIR "data"
#endif

using namespace qpricer;

namespace {

void write_asia_options(const std::string& path) {
    const auto stocks = load_stocks_csv(std::string(QPRICER_DATA_DIR) + "/asia_stocks.csv");
    const BinomialTree tree(800);
    const double maturity = 0.25;  // 3 months

    std::ofstream out(path);
    out << std::setprecision(10);
    out << "ticker,name,market,rate,dividend,carry,call,put,call_put_ratio,"
           "american_put,european_put_tree,early_exercise_premium\n";

    for (const auto& s : stocks) {
        const auto call = s.option(OptionType::Call, ExerciseStyle::European, maturity);
        const auto put = s.option(OptionType::Put, ExerciseStyle::European, maturity);
        const auto am = s.option(OptionType::Put, ExerciseStyle::American, maturity);

        const double c = BlackScholes::price(call);
        const double p = BlackScholes::price(put);
        // Price both puts on the same tree so discretization error cancels.
        const double am_px = tree.price(am);
        const double eu_px = tree.price(put);

        out << s.ticker << ",\"" << s.name << "\"," << s.market << ',' << call.rate << ','
            << s.dividend << ',' << call.rate - s.dividend << ',' << c << ',' << p << ','
            << c / p << ',' << am_px << ',' << eu_px << ',' << (am_px - eu_px) / eu_px << '\n';
    }
}

void write_convergence(const std::string& path) {
    OptionSpec opt;  // S = K = 100, r = 5%, sigma = 20%, T = 1, European call
    const double exact = BlackScholes::price(opt);

    std::ofstream out(path);
    out << std::setprecision(10) << "steps,price,abs_error\n";
    for (int n : {10, 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000}) {
        const double v = BinomialTree(n).price(opt);
        out << n << ',' << v << ',' << std::fabs(v - exact) << '\n';
    }
}

}  // namespace

int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "results";
    try {
        std::filesystem::create_directories(dir);
        write_asia_options(dir + "/asia_options.csv");
        write_convergence(dir + "/convergence.csv");
        std::cout << "Wrote " << dir << "/asia_options.csv and " << dir << "/convergence.csv\n";
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
