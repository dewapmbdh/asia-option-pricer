#pragma once

#include "qpricer/Option.hpp"

namespace qpricer {

/// Cox-Ross-Rubinstein binomial lattice. Handles both European and
/// American exercise; memory is O(steps) by rolling a single vector back.
class BinomialTree {
public:
    explicit BinomialTree(int steps = 500);

    double price(const OptionSpec& opt) const;
    int steps() const { return steps_; }

private:
    int steps_;
};

}  // namespace qpricer
