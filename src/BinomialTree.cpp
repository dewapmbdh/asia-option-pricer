#include "qpricer/BinomialTree.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace qpricer {

BinomialTree::BinomialTree(int steps) : steps_(steps) {
    if (steps_ < 1) throw std::invalid_argument("steps must be >= 1");
}

double BinomialTree::price(const OptionSpec& o) const {
    o.validate();
    const int n = steps_;
    const double dt = o.maturity / n;
    const double u = std::exp(o.vol * std::sqrt(dt));
    const double d = 1.0 / u;
    const double growth = std::exp((o.rate - o.dividend) * dt);
    const double p = (growth - d) / (u - d);
    if (p <= 0.0 || p >= 1.0)
        throw std::runtime_error("risk-neutral probability out of (0,1); increase steps");
    const double disc = std::exp(-o.rate * dt);
    const bool american = o.style == ExerciseStyle::American;

    // Terminal payoffs: node j has j up-moves.
    std::vector<double> v(n + 1);
    for (int j = 0; j <= n; ++j) {
        const double s = o.spot * std::pow(u, 2 * j - n);
        v[j] = payoff(o.type, s, o.strike);
    }

    // Roll back through the tree.
    for (int i = n - 1; i >= 0; --i) {
        for (int j = 0; j <= i; ++j) {
            double cont = disc * (p * v[j + 1] + (1.0 - p) * v[j]);
            if (american) {
                const double s = o.spot * std::pow(u, 2 * j - i);
                cont = std::max(cont, payoff(o.type, s, o.strike));
            }
            v[j] = cont;
        }
    }
    return v[0];
}

}  // namespace qpricer
