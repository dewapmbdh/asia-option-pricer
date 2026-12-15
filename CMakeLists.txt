cmake_minimum_required(VERSION 3.14)
project(asia_option_pricer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(qpricer
  src/BlackScholes.cpp
  src/BinomialTree.cpp
  src/MonteCarlo.cpp
  src/Markets.cpp
  src/StockData.cpp
)
target_include_directories(qpricer PUBLIC include)

if(MSVC)
  target_compile_options(qpricer PRIVATE /W4)
else()
  target_compile_options(qpricer PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(pricer apps/main.cpp)
target_link_libraries(pricer PRIVATE qpricer)

add_executable(asia_report apps/asia_report.cpp)
target_link_libraries(asia_report PRIVATE qpricer)
target_compile_definitions(asia_report PRIVATE QPRICER_DATA_DIR="${CMAKE_SOURCE_DIR}/data")

add_executable(chart_data apps/chart_data.cpp)
target_link_libraries(chart_data PRIVATE qpricer)
target_compile_definitions(chart_data PRIVATE QPRICER_DATA_DIR="${CMAKE_SOURCE_DIR}/data")

enable_testing()
add_executable(qpricer_tests tests/test_main.cpp)
target_link_libraries(qpricer_tests PRIVATE qpricer)
target_compile_definitions(qpricer_tests PRIVATE QPRICER_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
add_test(NAME qpricer_tests COMMAND qpricer_tests)
