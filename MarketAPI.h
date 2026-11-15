#ifndef MARKET_API_H
#define MARKET_API_H

#include "Stock.h"

#include <string>
#include <vector>

class MarketAPI {
public:
    MarketAPI();
    bool isConfigured() const;
    const std::string& getLastError() const;
    bool fetchStock(const std::string& symbol, Stock& result);
    bool fetchHistory(const std::string& symbol, std::vector<double>& prices);

private:
    std::string apiKey_;
    std::string lastError_;
    std::string request(const std::string& endpoint);
    static std::string normaliseSymbol(const std::string& symbol);
    static std::string displaySymbol(const std::string& symbol);
};

#endif

