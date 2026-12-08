cmake_minimum_required(VERSION 3.20)
project(StockForge VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(STOCKFORGE_BUILD_TESTS "Build StockForge unit and integration tests" ON)

# Support Homebrew paths automatically on macOS
if(APPLE AND EXISTS "/opt/homebrew")
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew" "/opt/homebrew/opt/mysql-connector-c++" "/opt/homebrew/opt/googletest")
    if(NOT DEFINED OPENSSL_ROOT_DIR AND EXISTS "/opt/homebrew/opt/openssl@3")
        set(OPENSSL_ROOT_DIR "/opt/homebrew/opt/openssl@3")
    endif()
endif()

find_package(OpenSSL REQUIRED)
if(NOT TARGET mysql::openssl)
    add_library(stockforge_mysql_openssl INTERFACE)
    target_link_libraries(stockforge_mysql_openssl INTERFACE OpenSSL::SSL OpenSSL::Crypto)
    add_library(mysql::openssl ALIAS stockforge_mysql_openssl)
endif()

find_package(mysql-concpp CONFIG REQUIRED)

add_library(stockforge_core STATIC
    src/config.cpp
    src/crypto.cpp
    src/database.cpp
    src/repositories.cpp
    src/formatter.cpp
    src/cli.cpp
)

target_include_directories(stockforge_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(stockforge_core
    PUBLIC
        mysql::concpp
)

target_compile_options(stockforge_core
    PRIVATE
        $<$<CXX_COMPILER_ID:Clang,AppleClang,GNU>:-Wall -Wextra -Wpedantic>
)

add_executable(stockforge src/main.cpp)
target_link_libraries(stockforge PRIVATE stockforge_core)

if(APPLE)
    set_target_properties(stockforge PROPERTIES
        BUILD_RPATH "/opt/homebrew/opt/mysql-connector-c++/lib;/opt/homebrew/lib"
        INSTALL_RPATH "/opt/homebrew/opt/mysql-connector-c++/lib;/opt/homebrew/lib"
    )
endif()

if(STOCKFORGE_BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG REQUIRED)

    add_executable(stockforge_tests
        tests/test_unit.cpp
        tests/test_integration_mysql.cpp
    )

    target_link_libraries(stockforge_tests
        PRIVATE
            stockforge_core
            GTest::gtest
            GTest::gtest_main
    )

    if(APPLE)
        set_target_properties(stockforge_tests PROPERTIES
            BUILD_RPATH "/opt/homebrew/opt/mysql-connector-c++/lib;/opt/homebrew/lib"
        )
    endif()

    include(GoogleTest)
    gtest_discover_tests(stockforge_tests)
endif()
