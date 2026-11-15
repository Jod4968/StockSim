cmake_minimum_required(VERSION 3.15)
project(StockSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(CURL REQUIRED)
find_package(nlohmann_json QUIET)

if (NOT nlohmann_json_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    )
    FetchContent_MakeAvailable(json)
endif()

add_executable(StockSim main.cpp Stock.cpp MarketAPI.cpp)
target_link_libraries(StockSim PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)

