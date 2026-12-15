// Demo: price one option three ways, show Greeks, implied vol, the early
// exercise premium of an American put, and binomial convergence.
//
// Usage: pricer [spot strike rate vol maturity [dividend]]
//   e.g. ./pricer 100 105 0.05 0.25 0.5

#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>

#include "qpricer/BinomialTree.hpp"
#include "qpricer/BlackScholes.hpp"
#include "qpricer/MonteCarlo.hpp"

using namespace qpricer;

namespace {

void print_header(const char* title) {
    std::cout << "\n== " << title << " " << std::string(50 - std::string(title).size(), '=')
              << "\n";
}

void price_report(OptionSpec opt) {
    const double bs = BlackScholes::price(opt);
    const double tree = BinomialTree(1000).price(opt);
    const MCResult mc = MonteCarlo(500'000).price(opt);

    std::cout << to_string(opt.type) << " (European)\n"
              << "  Black-Scholes : " << std::setw(10) << bs << "\n"
              << "  Binomial 1000 : " << std::setw(10) << tree
              << "   (err " << std::scientific << std::setprecision(2) << tree - bs
              << std::fixed << std::setprecision(6) << ")\n"
              << "  Monte Carlo   : " << std::setw(10) << mc.price << "   +/- " << mc.ci95()
              << " (95% CI, " << mc.paths << " paths)\n";

    const Greeks g = BlackScholes::greeks(opt);
    std::cout << "  Greeks: delta=" << g.delta << " gamma=" << g.gamma << " vega=" << g.vega
              << " theta=" << g.theta << " rho=" << g.rho << "\n";
}

}  // namespace

int main(int argc, char** argv) {
    OptionSpec opt;
    if (argc >= 6) {
        opt.spot = std::atof(argv[1]);
        opt.strike = std::atof(argv[2]);
        opt.rate = std::atof(argv[3]);
        opt.vol = std::atof(argv[4]);
        opt.maturity = std::atof(argv[5]);
        if (argc >= 7) opt.dividend = std::atof(argv[6]);
    }

    try {
        opt.validate();
        std::cout << std::fixed << std::setprecision(6);
        std::cout << "S=" << opt.spot << " K=" << opt.strike << " r=" << opt.rate
                  << " q=" << opt.dividend << " sigma=" << opt.vol << " T=" << opt.maturity
                  << "\n";

        print_header("Pricing");
        opt.type = OptionType::Call;
        price_report(opt);
        opt.type = OptionType::Put;
        price_report(opt);

        print_header("Put-call parity check");
        OptionSpec c = opt, p = opt;
        c.type = OptionType::Call;
        p.type = OptionType::Put;
        const double lhs = BlackScholes::price(c) - BlackScholes::price(p);
        const double rhs = opt.spot * std::exp(-opt.dividend * opt.maturity) -
                           opt.strike * std::exp(-opt.rate * opt.maturity);
        std::cout << "  C - P = " << lhs << "   S e^-qT - K e^-rT = " << rhs << "\n";

        print_header("Implied volatility round trip");
        const double target = BlackScholes::price(c);
        std::cout << "  call price " << target << " -> implied vol "
                  << BlackScholes::implied_vol(c, target) << "\n";

        print_header("American vs European put");
        OptionSpec am = p;
        am.style = ExerciseStyle::American;
        const double eu_px = BinomialTree(2000).price(p);
        const double am_px = BinomialTree(2000).price(am);
        std::cout << "  European " << eu_px << "  American " << am_px
                  << "  early-exercise premium " << am_px - eu_px << "\n";

        print_header("Binomial convergence (European call)");
        const double exact = BlackScholes::price(c);
        std::cout << "   steps        price        |error|\n";
        for (int n : {10, 50, 100, 500, 1000, 5000}) {
            const double v = BinomialTree(n).price(c);
            std::cout << std::setw(8) << n << "  " << std::setw(11) << v << "  "
                      << std::scientific << std::setprecision(3) << std::fabs(v - exact)
                      << std::fixed << std::setprecision(6) << "\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
