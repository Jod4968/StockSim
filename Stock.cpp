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

#include "MarketAPI.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <queue>
#include <sstream>
#include <unordered_map>
#include <vector>
#include <cctype>

struct Holding {
    int quantity = 0;
    double averagePrice = 0.0;
};

struct Transaction {
    std::string type;
    std::string symbol;
    int quantity = 0;
    double price = 0.0;
    double total = 0.0;
};

using Portfolio = std::unordered_map<std::string, Holding>;

constexpr double STARTING_BALANCE = 100000.0;

// Clear invalid input
void clearInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// Read money
double readMoney(const std::string& prompt) {
    double value;

    while (true) {
        std::cout << prompt;

        if (std::cin >> value &&
            std::isfinite(value) &&
            value >= 0.0) {
            return value;
        }

        std::cout << "Enter a valid non-negative amount.\n";
        clearInput();
    }
}

// Read quantity
int readQuantity(const std::string& prompt) {
    int value;

    while (true) {
        std::cout << prompt;

        if (std::cin >> value && value > 0) {
            return value;
        }

        std::cout << "Enter a positive whole number.\n";
        clearInput();
    }
}

// Read stock symbol
std::string readSymbol() {
    std::string symbol;

    std::cout << "Symbol (example: RELIANCE): ";
    std::cin >> symbol;

    std::transform(
        symbol.begin(),
        symbol.end(),
        symbol.begin(),
        [](unsigned char c) {
            return std::toupper(c);
        }
    );

    return symbol;
}

// Save application data
void saveData(
    double balance,
    const Portfolio& portfolio,
    const std::vector<Transaction>& transactions
) {
    std::ofstream wallet("data/wallet.txt");

    wallet << std::setprecision(17)
           << balance << '\n';

    std::ofstream holdings("data/portfolio.txt");

    for (const auto& [symbol, holding] : portfolio) {
        holdings << symbol << ' '
                 << holding.quantity << ' '
                 << holding.averagePrice << '\n';
    }

    std::ofstream history("data/transactions.txt");

    for (const auto& transaction : transactions) {
        history << transaction.type << ' '
                << transaction.symbol << ' '
                << transaction.quantity << ' '
                << transaction.price << '\n';
    }
}

// Load application data
void loadData(
    double& balance,
    Portfolio& portfolio,
    std::vector<Transaction>& transactions
) {
    std::ifstream wallet("data/wallet.txt");

    if (!(wallet >> balance)) {
        balance = STARTING_BALANCE;
    }

    std::ifstream holdings("data/portfolio.txt");

    std::string symbol;
    Holding holding;

    while (holdings >> symbol
                    >> holding.quantity
                    >> holding.averagePrice) {
        portfolio[symbol] = holding;
    }

    std::ifstream history("data/transactions.txt");

    Transaction transaction;

    while (history >> transaction.type
                   >> transaction.symbol
                   >> transaction.quantity
                   >> transaction.price) {

        transaction.total =
            transaction.quantity * transaction.price;

        transactions.push_back(transaction);
    }
}

// Fetch stock from API
bool fetch(
    MarketAPI& api,
    const std::string& symbol,
    Stock& stock
) {
    if (api.fetchStock(symbol, stock)) {
        return true;
    }

    std::cout << "Price unavailable: "
              << api.getLastError() << '\n';

    return false;
}

// Market overview
void overview(
    MarketAPI& api,
    const std::vector<std::string>& watchlist
) {
    std::cout << "\n========== MARKET OVERVIEW ==========\n";

    for (const auto& symbol : watchlist) {

        Stock stock;

        if (fetch(api, symbol, stock)) {

            std::cout << std::left
                      << std::setw(12) << stock.getSymbol()
                      << std::setw(28) << stock.getCompanyName()
                      << "Rs "
                      << std::fixed
                      << std::setprecision(2)
                      << stock.getCurrentPrice()
                      << " ("
                      << stock.getChangePercent()
                      << "%) ["
                      << stock.getSource()
                      << "]\n";
        }
    }
}

// Buy stock
void buy(
    MarketAPI& api,
    double& balance,
    Portfolio& portfolio,
    std::vector<Transaction>& transactions
) {
    const std::string symbol = readSymbol();

    const int quantity = readQuantity("Quantity: ");

    Stock stock;

    if (!fetch(api, symbol, stock)) {
        return;
    }

    const double total =
        quantity * stock.getCurrentPrice();

    if (total > balance) {
        std::cout << "Insufficient balance. Required Rs "
                  << total << ".\n";
        return;
    }

    Holding& holding = portfolio[stock.getSymbol()];

    const double oldValue =
        holding.quantity * holding.averagePrice;

    holding.quantity += quantity;

    holding.averagePrice =
        (oldValue + total) / holding.quantity;

    balance -= total;

    transactions.push_back({
        "BUY",
        stock.getSymbol(),
        quantity,
        stock.getCurrentPrice(),
        total
    });

    std::cout << "Bought "
              << quantity
              << " shares. [API price]\n";
}

// Sell stock
void sell(
    MarketAPI& api,
    double& balance,
    Portfolio& portfolio,
    std::vector<Transaction>& transactions
) {
    const std::string symbol = readSymbol();

    const int quantity = readQuantity("Quantity: ");

    auto found = portfolio.find(symbol);

    if (found == portfolio.end() ||
        found->second.quantity < quantity) {

        std::cout << "Insufficient stock quantity.\n";
        return;
    }

    Stock stock;

    if (!fetch(api, symbol, stock)) {
        return;
    }

    const double total =
        quantity * stock.getCurrentPrice();

    const double profit =
        quantity *
        (stock.getCurrentPrice() -
         found->second.averagePrice);

    balance += total;

    found->second.quantity -= quantity;

    if (found->second.quantity == 0) {
        portfolio.erase(found);
    }

    transactions.push_back({
        "SELL",
        stock.getSymbol(),
        quantity,
        stock.getCurrentPrice(),
        total
    });

    std::cout << "Sold shares. Realized P/L: Rs "
              << profit << " [API price]\n";
}

// Display portfolio
void showPortfolio(
    MarketAPI& api,
    const Portfolio& portfolio
) {
    std::cout << "\n========== PORTFOLIO ==========\n";

    if (portfolio.empty()) {
        std::cout << "No holdings.\n";
        return;
    }

    for (const auto& [symbol, holding] : portfolio) {

        Stock stock;

        if (!fetch(api, symbol, stock)) {
            continue;
        }

        const double invested =
            holding.quantity * holding.averagePrice;

        const double current =
            holding.quantity * stock.getCurrentPrice();

        std::cout << symbol
                  << " qty " << holding.quantity
                  << " avg Rs " << holding.averagePrice
                  << " current Rs " << stock.getCurrentPrice()
                  << " invested Rs " << invested
                  << " value Rs " << current
                  << " P/L Rs " << current - invested
                  << '\n';
    }
}

// Transaction history
void showHistory(
    const std::vector<Transaction>& transactions
) {
    std::cout << "\n========== TRANSACTION HISTORY ==========\n";

    if (transactions.empty()) {
        std::cout << "No transactions.\n";
        return;
    }

    for (const auto& item : transactions) {

        std::cout << item.type
                  << ' ' << item.symbol
                  << " qty " << item.quantity
                  << " price Rs " << item.price
                  << " total Rs " << item.total
                  << '\n';
    }
}

// Calculate moving average
double movingAverage(
    const std::vector<double>& prices,
    int days
) {
    if (prices.empty() || days <= 0) {
        return 0.0;
    }

    const int count =
        std::min<int>(days, prices.size());

    double total = 0.0;

    for (int i = static_cast<int>(prices.size()) - count;
         i < static_cast<int>(prices.size());
         i++) {

        total += prices[i];
    }

    return total / count;
}

// Calculate maximum historical profit
double maximumProfit(
    const std::vector<double>& prices
) {
    double lowest =
        std::numeric_limits<double>::max();

    double best = 0.0;

    for (double price : prices) {

        lowest = std::min(lowest, price);

        best = std::max(
            best,
            price - lowest
        );
    }

    return best;
}


// Wallet menu
void walletMenu(double& balance) {

    std::cout << "\n========== WALLET ==========\n";

    std::cout << "Available balance: Rs "
              << balance << '\n';

    std::cout << "1. Deposit\n";
    std::cout << "2. Withdraw\n";
    std::cout << "3. Back\n";

    std::cout << "Select: ";

    int choice;

    if (!(std::cin >> choice)) {
        clearInput();
        return;
    }

    if (choice == 1) {

        balance += readMoney("Deposit amount: ");

    }

    else if (choice == 2) {

        const double amount =
            readMoney("Withdraw amount: ");

        if (amount > balance) {
            std::cout << "Insufficient wallet balance.\n";
        }
        else {
            balance -= amount;
        }
    }
}

// ================= MAIN =================

int main() {

    // Initialize API
    MarketAPI api;

    if (api.isConfigured()) {

        std::cout << "\nAPI Key loaded successfully!\n";
        std::cout << "Finnhub connection is configured.\n";

    }
    else {

        std::cout << "\nAPI Key not found!\n";
        std::cout << "Check your .env file.\n";

    }

    // Initialize wallet and portfolio
    double balance = STARTING_BALANCE;

    Portfolio portfolio;

    std::vector<Transaction> transactions;

    loadData(balance, portfolio, transactions);

    // Default watchlist
    std::vector<std::string> watchlist = {
    "AAPL",
    "MSFT",
    "NVDA"
};

    int choice = 0;

    // Main application loop
    while (choice != 9) {

        std::cout << "\n========== STOCK SIMULATOR ==========\n";

        std::cout << "1. Market Overview\n";
        std::cout << "2. Search Stock\n";
        std::cout << "3. Buy Stock\n";
        std::cout << "4. Sell Stock\n";
        std::cout << "5. My Portfolio\n";
        std::cout << "6. Transaction History\n";
        std::cout << "7. Wallet\n";
        std::cout << "8. Exit\n";

        std::cout << "\nSelect option: ";

        if (!(std::cin >> choice)) {
            clearInput();
            continue;
        }

        if (choice == 1) {

            overview(api, watchlist);

        }

        else if (choice == 2) {

            Stock stock;

            if (fetch(api, readSymbol(), stock)) {

                std::cout << stock.getCompanyName()
                          << " Rs "
                          << stock.getCurrentPrice()
                          << " ("
                          << stock.getChangePercent()
                          << "%) ["
                          << stock.getSource()
                          << "]\n";
            }
        }

        else if (choice == 3) {

            buy(api, balance, portfolio, transactions);

        }

        else if (choice == 4) {

            sell(api, balance, portfolio, transactions);

        }

        else if (choice == 5) {

            showPortfolio(api, portfolio);

        }

        else if (choice == 6) {

            showHistory(transactions);

        }

        else if (choice == 7) {

            walletMenu(balance);

        }

        else if (choice != 8) {

            std::cout << "Invalid option.\n";

        }

        // Save after every operation
        saveData(balance, portfolio, transactions);
    }

    std::cout << "\nData saved. Goodbye!\n";

    return 0;
}
