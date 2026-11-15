
#include "MarketAPI.h"

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <sstream>
#include <algorithm>
#include <cctype>

#include <curl/curl.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {

// Receives HTTP response data from libcurl
size_t writeResponse(void* contents, size_t size, size_t count, void* userData) {
    auto* response = static_cast<std::string*>(userData);

    size_t totalSize = size * count;
    response->append(static_cast<char*>(contents), totalSize);

    return totalSize;
}

// Encodes URL parameters safely
std::string urlEncode(CURL* curl, const std::string& value) {
    char* encoded = curl_easy_escape(curl, value.c_str(), 0);

    if (encoded == nullptr) {
        return value;
    }

    std::string result(encoded);
    curl_free(encoded);

    return result;
}

// Removes unnecessary whitespace
std::string trim(const std::string& value) {
    const size_t start = value.find_first_not_of(" \t\r\n");

    if (start == std::string::npos) {
        return "";
    }

    const size_t end = value.find_last_not_of(" \t\r\n");

    return value.substr(start, end - start + 1);
}

}

// ==========================================
// CONSTRUCTOR
// ==========================================

MarketAPI::MarketAPI() {

    // First check system environment variables
    const char* key = std::getenv("FINNHUB_API_KEY");

    if (key != nullptr && std::string(key).length() > 0) {
        apiKey_ = trim(key);
    }

    // If environment variable is unavailable, read .env
    if (apiKey_.empty()) {

        std::ifstream file(".env");
        std::string line;

        while (std::getline(file, line)) {

            line = trim(line);

            if (line.empty() || line[0] == '#') {
                continue;
            }

            size_t pos = line.find('=');

            if (pos == std::string::npos) {
                continue;
            }

            std::string name = trim(line.substr(0, pos));
            std::string value = trim(line.substr(pos + 1));

            if (name == "FINNHUB_API_KEY") {

                // Remove optional surrounding quotes
                if (value.length() >= 2 &&
                    ((value.front() == '"' && value.back() == '"') ||
                     (value.front() == '\'' && value.back() == '\''))) {

                    value = value.substr(1, value.length() - 2);
                }

                apiKey_ = value;
                break;
            }
        }
    }

    curl_global_init(CURL_GLOBAL_DEFAULT);
}

// ==========================================
// CONFIGURATION
// ==========================================

bool MarketAPI::isConfigured() const {
    return !apiKey_.empty();
}

const std::string& MarketAPI::getLastError() const {
    return lastError_;
}

// ==========================================
// SYMBOL HANDLING
// ==========================================

std::string MarketAPI::normaliseSymbol(const std::string& symbol) {

    if (symbol.find(':') != std::string::npos) {
        return symbol;
    }

    return  symbol;
}

std::string MarketAPI::displaySymbol(const std::string& symbol) {

    const auto colon = symbol.find(':');

    if (colon == std::string::npos) {
        return symbol;
    }

    return symbol.substr(colon + 1);
}

// ==========================================
// HTTP REQUEST
// ==========================================

std::string MarketAPI::request(const std::string& endpoint) {

    lastError_.clear();

    if (!isConfigured()) {
        lastError_ = "FINNHUB_API_KEY is not configured.";
        return {};
    }

    CURL* curl = curl_easy_init();

    if (curl == nullptr) {
        lastError_ = "Could not initialise libcurl.";
        return {};
    }

    std::string response;

    const std::string url =
        "https://finnhub.io/api/v1/" +
        endpoint +
        "&token=" +
        urlEncode(curl, apiKey_);

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeResponse);

    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);

    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

    const CURLcode code = curl_easy_perform(curl);

    long status = 0;

    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    curl_easy_cleanup(curl);

    if (code != CURLE_OK) {

        lastError_ =
            std::string("HTTP request failed: ") +
            curl_easy_strerror(code);

        return {};
    }

    if (status == 429) {
        lastError_ = "Finnhub rate limit reached. Try again later.";
        return {};
    }

    if (status < 200 || status >= 300) {

        lastError_ =
            "Finnhub returned HTTP status " +
            std::to_string(status) + ".";

        return {};
    }

    return response;
}

// ==========================================
// FETCH CURRENT STOCK PRICE
// ==========================================

bool MarketAPI::fetchStock(const std::string& input, Stock& result) {
std::cout << "\n========== NEW DEBUG VERSION RUNNING ==========\n";
    const std::string symbol = normaliseSymbol(input);

    std::cout << "\n[DEBUG] Requesting: " << symbol << '\n';

    const std::string response =
        request("quote?symbol=" + urlEncode(
            []() {
                CURL* c = curl_easy_init();
                return c;
            }(), symbol
        ));

    // Check HTTP/network error
    if (response.empty()) {

        std::cout << "[DEBUG] Request failed: "
                  << lastError_ << '\n';

        return false;
    }

    // Print actual API response for debugging
    std::cout << "[DEBUG] Finnhub response: "
              << response << '\n';

    try {

        const json data = json::parse(response);

        // Check API response structure
        if (!data.contains("c") || !data.contains("dp")) {

            lastError_ =
                "Finnhub response does not contain current price or percentage change.";

            return false;
        }

        if (!data["c"].is_number() || !data["dp"].is_number()) {

            lastError_ = "Finnhub returned invalid price data.";

            return false;
        }

        const double currentPrice = data["c"].get<double>();

        const double changePercent = data["dp"].get<double>();

        if (currentPrice <= 0.0) {

            lastError_ =
                "No current price was returned for " +
                displaySymbol(symbol) + ".";

            return false;
        }

        // Fetch company name
        std::string company = displaySymbol(symbol);

        const std::string profile =
            request("stock/profile2?symbol=" + symbol);

        if (!profile.empty()) {

            try {

                const json profileData = json::parse(profile);

                if (profileData.contains("name") &&
                    profileData["name"].is_string()) {

                    company =
                        profileData["name"].get<std::string>();
                }

            }
            catch (const json::exception&) {
                // Keep the symbol as company name if profile parsing fails
            }
        }

        // Create Stock object
        result = Stock(
            displaySymbol(symbol),
            company,
            currentPrice,
            changePercent,
            "API (Finnhub)"
        );

        lastError_.clear();

        return true;

    }
    catch (const json::exception& error) {

        lastError_ =
            std::string("Invalid JSON from Finnhub: ") +
            error.what();

        return false;
    }
}

// ==========================================
// FETCH HISTORICAL STOCK PRICES
// ==========================================

bool MarketAPI::fetchHistory(
    const std::string& input,
    std::vector<double>& prices
) {

    const std::string symbol = normaliseSymbol(input);

    const std::time_t now = std::time(nullptr);

    const std::string endpoint =
        "stock/candle?symbol=" + symbol +
        "&resolution=D&from=" +
        std::to_string(now - 30 * 24 * 60 * 60) +
        "&to=" +
        std::to_string(now);

    const std::string response = request(endpoint);

    if (response.empty()) {
        return false;
    }

    try {

        const json data = json::parse(response);

        if (!data.contains("s") ||
            data["s"] != "ok" ||
            !data.contains("c")) {

            lastError_ =
                "Historical prices are unavailable for " +
                displaySymbol(symbol) + ".";

            return false;
        }

        prices = data["c"].get<std::vector<double>>();

        return !prices.empty();

    }
    catch (const json::exception& error) {

        lastError_ =
            std::string("Invalid historical JSON: ") +
            error.what();

        return false;
    }
}
