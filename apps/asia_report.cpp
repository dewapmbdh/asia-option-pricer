// Price options on Southeast Asian, Hong Kong and South Korean stocks.
//
// Usage: asia_report [--csv PATH] [--market CODE] [--maturity YEARS] [--moneyness K/S]
//   asia_report                              all markets, 3-month ATM options
//   asia_report --market ID --maturity 0.5   Indonesia only, 6-month options
//   asia_report --moneyness 1.1              10% out-of-the-money calls
//   asia_report --markets                    list markets and their rates

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>

#include "qpricer/BinomialTree.hpp"
#include "qpricer/BlackScholes.hpp"
#include "qpricer/Markets.hpp"
#include "qpricer/StockData.hpp"

#ifndef QPRICER_DATA_DIR
#define QPRICER_DATA_DIR "data"
#endif

using namespace qpricer;

namespace {

void list_markets() {
    std::cout << std::left << std::setw(5) << "Code" << std::setw(13) << "Country" << std::setw(5)
              << "Ccy" << std::right << std::setw(8) << "Rate" << "  " << std::left << std::setw(30)
              << "Benchmark" << "As of\n"
              << std::string(75, '-') << "\n";
    for (const auto& m : asia_markets())
        std::cout << std::left << std::setw(5) << m.code << std::setw(13) << m.country
                  << std::setw(5) << m.currency << std::right << std::setw(7) << std::fixed
                  << std::setprecision(2) << m.rate * 100 << "%  " << std::left << std::setw(30)
                  << m.rate_name << m.as_of << "\n";
}

void usage() {
    std::cerr << "usage: asia_report [--csv PATH] [--market CODE] [--maturity YEARS] "
                 "[--moneyness K/S] [--markets]\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::string csv = std::string(QPRICER_DATA_DIR) + "/asia_stocks.csv";
    std::string market_filter;
    double maturity = 0.25;
    double moneyness = 1.0;

    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) { usage(); std::exit(2); }
            return argv[++i];
        };
        if (a == "--csv") csv = next();
        else if (a == "--market") market_filter = next();
        else if (a == "--maturity") maturity = std::atof(next().c_str());
        else if (a == "--moneyness") moneyness = std::atof(next().c_str());
        else if (a == "--markets") { list_markets(); return 0; }
        else { usage(); return 2; }
    }

    try {
        if (!market_filter.empty()) market_filter = find_market(market_filter).code;
        const auto stocks = load_stocks_csv(csv);
        const BinomialTree tree(800);

        std::cout << "Asia equity options: T = " << maturity << "y, strike = " << moneyness
                  << " x spot\n"
                  << "(Prices in local currency. Sample inputs: see data/asia_stocks.csv)\n";

        std::string current;
        for (const auto& s : stocks) {
            if (!market_filter.empty() && s.market != market_filter) continue;
            const Market& m = find_market(s.market);

            if (s.market != current) {
                current = s.market;
                std::cout << "\n== " << m.country << " (" << m.exchange << ")  " << m.currency
                          << ", r = " << std::fixed << std::setprecision(2) << m.rate * 100
                          << "% " << m.rate_name << "\n"
                          << std::left << std::setw(11) << "Ticker" << std::setw(26) << "Name"
                          << std::right << std::setw(12) << "Spot" << std::setw(12) << "Call"
                          << std::setw(12) << "Put (EU)" << std::setw(12) << "Put (AM)"
                          << std::setw(8) << "Delta" << std::setw(8) << "Vol" << "\n";
            }

            const auto call = s.option(OptionType::Call, ExerciseStyle::European, maturity, moneyness);
            const auto put = s.option(OptionType::Put, ExerciseStyle::European, maturity, moneyness);
            const auto am_put = s.option(OptionType::Put, ExerciseStyle::American, maturity, moneyness);

            // Large-unit currencies (IDR, VND, KRW) need no decimals.
            const int dp = s.spot >= 1000 ? 0 : 2;
            std::cout << std::left << std::setw(11) << s.ticker << std::setw(26) << s.name.substr(0, 25)
                      << std::right << std::fixed << std::setprecision(dp)
                      << std::setw(12) << s.spot
                      << std::setw(12) << BlackScholes::price(call)
                      << std::setw(12) << BlackScholes::price(put)
                      << std::setw(12) << tree.price(am_put)
                      << std::setprecision(3) << std::setw(8) << BlackScholes::greeks(call).delta
                      << std::setprecision(0) << std::setw(7) << s.vol * 100 << "%\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
