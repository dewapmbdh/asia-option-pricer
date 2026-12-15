#include "qpricer/Markets.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace qpricer {

// Benchmark rates as published by each central bank / administrator.
// UPDATE THESE before using the pricer for anything real: rates change at
// every policy meeting. Sources are listed in README.md.
const std::vector<Market>& asia_markets() {
    static const std::vector<Market> markets = {
        // code  country        exchange                              ccy    rate     rate name                       as of
        {"SG", "Singapore",   "Singapore Exchange (SGX)",            "SGD", 0.0139, "3M compounded SORA",           "2026-12-02"},
        {"MY", "Malaysia",    "Bursa Malaysia",                      "MYR", 0.0275, "Overnight Policy Rate (OPR)",  "2026-09-03"},
        {"TH", "Thailand",    "Stock Exchange of Thailand (SET)",    "THB", 0.0100, "BOT policy rate",              "2026-10-28"},
        {"ID", "Indonesia",   "Indonesia Stock Exchange (IDX)",      "IDR", 0.0600, "BI-Rate",                      "2026-11-18"},
        {"PH", "Philippines", "Philippine Stock Exchange (PSE)",     "PHP", 0.0550, "BSP overnight RRP rate",       "2026-10-22"},
        {"VN", "Vietnam",     "Ho Chi Minh Stock Exchange (HOSE)",   "VND", 0.0450, "SBV refinancing rate",         "2026-07-01"},
        {"HK", "Hong Kong",   "Hong Kong Exchanges (HKEX)",          "HKD", 0.0450, "HKMA Base Rate",               "2026-12-10"},
        {"KR", "South Korea", "Korea Exchange (KRX)",                "KRW", 0.0325, "BOK Base Rate",                "2026-11-26"},
    };
    return markets;
}

const Market& find_market(const std::string& code) {
    std::string up = code;
    std::transform(up.begin(), up.end(), up.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    for (const auto& m : asia_markets())
        if (m.code == up) return m;
    throw std::out_of_range("unknown market code: " + code);
}

}  // namespace qpricer
