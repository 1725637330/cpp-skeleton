cmake_minimum_required(VERSION 3.28)
project(cpp_skeleton VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 不用 C++20 模块。关掉模块扫描，否则 CMake 会给编译命令塞
# -fmodules-ts / -fmodule-mapper 这类 GCC 专属参数，clangd 会报 Unknown argument
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(ENABLE_ASAN "Build with AddressSanitizer + UBSan" OFF)

find_package(Threads REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(spdlog REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(HTTPLIB REQUIRED IMPORTED_TARGET cpp-httplib)
pkg_check_modules(MYSQL REQUIRED IMPORTED_TARGET mysqlclient)

if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# ---- 纯业务逻辑：不依赖网络和数据库，方便单测 ----
add_library(app_core
    src/greet.cpp
    src/validation.cpp
)
target_include_directories(app_core PUBLIC include)
target_link_libraries(app_core PUBLIC nlohmann_json::nlohmann_json)
target_compile_options(app_core PRIVATE -Wall -Wextra -Wpedantic)

# ---- 数据库访问层 ----
add_library(app_db
    src/config.cpp
    src/db.cpp
)
target_include_directories(app_db PUBLIC include)
target_link_libraries(app_db PUBLIC
    PkgConfig::MYSQL
    nlohmann_json::nlohmann_json
    spdlog::spdlog
)
target_compile_options(app_db PRIVATE -Wall -Wextra -Wpedantic)

# ---- HTTP 服务可执行文件 ----
add_executable(cpp_skeleton
    src/main.cpp
    src/server.cpp
)
target_include_directories(cpp_skeleton PRIVATE include)
target_link_libraries(cpp_skeleton PRIVATE
    app_core
    app_db
    PkgConfig::HTTPLIB
    spdlog::spdlog
    Threads::Threads
)
target_compile_options(cpp_skeleton PRIVATE -Wall -Wextra -Wpedantic)

# ---- 单元测试 ----
include(CTest)
find_package(GTest QUIET)
if(BUILD_TESTING AND GTest_FOUND)
    add_executable(app_tests
        tests/test_greet.cpp
        tests/test_validation.cpp
    )
    target_link_libraries(app_tests PRIVATE app_core GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(app_tests)
endif()