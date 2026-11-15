#ifndef STOCK_H
#define STOCK_H

#include <string>
#include <vector>

class Stock {
public:
    Stock() = default;
    Stock(std::string symbol, std::string companyName, double currentPrice,
          double changePercent, std::string source,
          std::vector<double> history = {});

    const std::string& getSymbol() const;
    const std::string& getCompanyName() const;
    double getCurrentPrice() const;
    double getChangePercent() const;
    const std::string& getSource() const;
    const std::vector<double>& getHistory() const;

private:
    std::string symbol_;
    std::string companyName_;
    double currentPrice_ = 0.0;
    double changePercent_ = 0.0;
    std::string source_ = "unknown";
    std::vector<double> history_;
};

#endif

