#include "Stock.h"

#include <utility>

Stock::Stock(std::string symbol, std::string companyName, double currentPrice,
             double changePercent, std::string source,
             std::vector<double> history)
    : symbol_(std::move(symbol)), companyName_(std::move(companyName)),
      currentPrice_(currentPrice), changePercent_(changePercent),
      source_(std::move(source)), history_(std::move(history)) {}

const std::string& Stock::getSymbol() const { return symbol_; }
const std::string& Stock::getCompanyName() const { return companyName_; }
double Stock::getCurrentPrice() const { return currentPrice_; }
double Stock::getChangePercent() const { return changePercent_; }
const std::string& Stock::getSource() const { return source_; }
const std::vector<double>& Stock::getHistory() const { return history_; }

