cmake_minimum_required(VERSION 3.16)

project(atc_backtester VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

include(FetchContent)

# Библиотека для парсинга JSON
FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(json)

FetchContent_Declare(
  date
  GIT_REPOSITORY https://github.com/HowardHinnant/date.git
  GIT_TAG v3.0.1
)
FetchContent_MakeAvailable(date)

add_executable(backtester src/main.cpp)

find_package(Threads REQUIRED)
target_link_libraries(
    backtester
    PRIVATE
        Threads::Threads
        nlohmann_json::nlohmann_json
        date::date
)
