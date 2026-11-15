# StockSim

StockSim is a small C++17 terminal stock-market simulator for Indian NSE symbols.
It uses Finnhub for live quotes and daily candles, libcurl for HTTP, and
nlohmann/json for parsing.

## Setup

1. Create a free Finnhub API key.
2. Set it in the shell; do not put it in source control:

   **PowerShell**
   ```powershell
   $env:FINNHUB_API_KEY="your_key"
   ```

3. Configure and build:

   ```powershell
   cmake -S . -B build
   cmake --build build
   .\build\StockSim.exe
   ```

The first CMake configure can download nlohmann/json if it is not installed.
Install libcurl and CMake's `find_package(CURL)` dependencies on your system.

## Features

- Market overview and symbol search using API prices.
- Virtual wallet with a starting balance of Rs 1,00,000.
- Buy/sell validation, weighted average cost, realized profit/loss.
- File persistence in `data/wallet.txt`, `data/portfolio.txt`, and
  `data/transactions.txt`.
- Top-5 ranking with `sort` and `priority_queue`.
- Seven-day moving average and O(n) maximum historical profit.

Prices are labeled `API (Finnhub)`. The program does not fabricate or silently
substitute prices. Finnhub errors, missing data, invalid JSON, and HTTP 429 rate
limits are shown to the user. NSE symbol support and quote availability depend
on the Finnhub account and current market data entitlements.

## Limitations

This is an educational simulator, not a brokerage. It has no database,
authentication, order execution, market-hours modelling, or tax/fee calculation.
The simple persistence files are intended for one local user.
