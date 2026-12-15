#include "qpricer/StockData.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace qpricer {

OptionSpec Stock::option(OptionType type, ExerciseStyle style, double maturity,
                         double moneyness) const {
    OptionSpec o;
    o.type = type;
    o.style = style;
    o.spot = spot;
    o.strike = spot * moneyness;
    o.rate = find_market(market).rate;
    o.dividend = dividend;
    o.vol = vol;
    o.maturity = maturity;
    o.validate();
    return o;
}

namespace {

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> out;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) out.push_back(trim(field));
    return out;
}

double to_double(const std::string& s, int line_no, const char* what) {
    try {
        std::size_t used = 0;
        const double v = std::stod(s, &used);
        if (used != s.size()) throw std::invalid_argument(s);
        return v;
    } catch (const std::exception&) {
        throw std::runtime_error("line " + std::to_string(line_no) + ": bad " + what +
                                 " value '" + s + "'");
    }
}

}  // namespace

std::vector<Stock> parse_stocks_csv(std::istream& in) {
    std::vector<Stock> stocks;
    std::string line;
    int line_no = 0;
    bool header_seen = false;

    while (std::getline(in, line)) {
        ++line_no;
        const std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;
        if (!header_seen) {  // first real line is the header
            header_seen = true;
            continue;
        }
        const auto f = split(t);
        if (f.size() != 6)
            throw std::runtime_error("line " + std::to_string(line_no) + ": expected 6 fields, got " +
                                     std::to_string(f.size()));
        Stock s;
        s.ticker = f[0];
        s.name = f[1];
        s.market = f[2];
        s.spot = to_double(f[3], line_no, "spot");
        s.vol = to_double(f[4], line_no, "vol");
        s.dividend = to_double(f[5], line_no, "dividend");
        try {
            find_market(s.market);
        } catch (const std::out_of_range& e) {
            throw std::runtime_error("line " + std::to_string(line_no) + ": " + e.what());
        }
        if (s.spot <= 0 || s.vol <= 0)
            throw std::runtime_error("line " + std::to_string(line_no) + ": spot and vol must be > 0");
        stocks.push_back(s);
    }
    return stocks;
}

std::vector<Stock> load_stocks_csv(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("cannot open " + path);
    return parse_stocks_csv(f);
}

}  // namespace qpricer
