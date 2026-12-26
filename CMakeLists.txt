cmake_minimum_required(VERSION 3.16)
project(k-SPwLO LANGUAGES CXX)

# ==========================================
# 0. 使用统一语言标准，默认测量优化后的实现
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
endif()
# 增量编译时复用未变更的翻译单元
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # 统一 Make 和 Ninja 的日志源码路径
    file(RELATIVE_PATH SOURCE_PREFIX "${CMAKE_BINARY_DIR}" "${CMAKE_SOURCE_DIR}")
    add_compile_options("-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=")
    if(SOURCE_PREFIX)
        add_compile_options("-fmacro-prefix-map=${SOURCE_PREFIX}=")
    endif()
    # 启用本机指令集，如需跨平台部署可关闭此选项
    option(KSP_NATIVE "针对本机处理器优化" ON)
    if(KSP_NATIVE AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
        add_compile_options(-march=native)
    endif()
endif()
if(CMAKE_GENERATOR MATCHES "Ninja")
    # Boost 模板编译占内存，给开发机保留资源
    set_property(GLOBAL PROPERTY JOB_POOLS compile_pool=10)
    set(CMAKE_JOB_POOL_COMPILE compile_pool)
endif()

# ==========================================
# 1. 共用核心对象，日志实现只由各入口引入一次
find_package(Boost REQUIRED)
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
add_library(solver_core OBJECT ${CORE_SOURCES})
target_link_libraries(solver_core PUBLIC Boost::boost pthread)
# 仅暴露仓库内置第三方头所在目录，保持各入口使用相同版本
target_include_directories(solver_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/util"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/util/logger"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/map/node_finder")
# 从构建目录和仓库外运行时都能定位示例数据
target_compile_definitions(solver_core PUBLIC KSP_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
add_executable(run_solver src/main.cpp)
target_link_libraries(run_solver PRIVATE solver_core)

# ==========================================
# 2. 仅在本地环境中有 Google Test 时构建单元测试
find_package(GTest QUIET)
if(GTest_FOUND)
    enable_testing()
    include(GoogleTest)
    file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS "test/*.cpp" "test/*.t.cpp")
    add_executable(test_solver ${TEST_SOURCES})
    target_link_libraries(test_solver PRIVATE solver_core GTest::GTest)
    gtest_discover_tests(test_solver XML_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/Testing")
else()
    message(WARNING "找不到 GTest，未构建 test_solver")
endif()

# ==========================================
# 3. 仅在本地环境中有 Google Benchmark 时构建benchmark
find_package(benchmark CONFIG QUIET)
if(TARGET benchmark::benchmark)
    add_executable(bench_solver bench/main.bench.cpp)
    target_link_libraries(bench_solver PRIVATE solver_core benchmark::benchmark)
else()
    message(STATUS "找不到 Google Benchmark，跳过 bench_solver")
endif()
