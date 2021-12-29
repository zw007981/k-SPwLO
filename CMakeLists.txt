cmake_minimum_required(VERSION 3.16)
project(k-SPwLO)
set(CMAKE_CXX_STANDARD 17)

# See https://bugzilla.redhat.com/show_bug.cgi?id=1485641 for details.
if("${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU")
  add_definitions(-fno-new-ttp-matching)
endif()
# 开启缓存预编译。
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
  message(STATUS "在k-SPwLO中开启缓存预编译。")
  set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE ccache)
  set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK ccache)
endif()

# 运行基于k-SPwLO的路径规划求解器。
set(Boost_USE_MULTITHREADED TRUE)
add_definitions(-DBOOST_LOG_DYN_LTINK)
find_package(
  Boost REQUIRED
  COMPONENTS log date_time
  REQUIRED)
file(
  GLOB
  SOLVER_SRC
  CONFIGURE_DEPENDS
  "src/container/*.cpp"
  "src/container/*.hpp"
  "src/map/vertex_finder/*.cpp"
  "src/map/*.cpp"
  "src/solver/*.cpp"
  "src/utils/logger/*.cpp"
  "src/utils/*.cpp"
  "src/utils/*.hpp")
add_executable(run_solver src/main.cpp ${SOLVER_SRC})
target_link_libraries(run_solver ${Boost_LIBRARIES})

# 运行单元测试。
enable_testing()
include(GoogleTest)
find_package(GTest REQUIRED)
file(GLOB TEST_SRC CONFIGURE_DEPENDS "tests/*.t.cpp")
add_executable(test_solver ${SOLVER_SRC} ${TEST_SRC})
target_link_libraries(test_solver ${Boost_LIBRARIES} gmock gtest)
gtest_discover_tests(test_solver XML_OUTPUT_DIR
                     ${CMAKE_CURRENT_BINARY_DIR}/Testing)

# 开启头文件预编译。
message(STATUS "在k-SPwLO中开启头文件预编译。")
file(
  GLOB
  HEADER_TO_PRECOMPILE
  "src/container/*.h"
  "src/container/*.hpp"
  "src/map/vertex_finder/*.h"
  "src/utils/logger/*.h"
  "src/utils/*.h"
  "src/utils/*.hpp")
target_precompile_headers(run_solver PRIVATE ${HEADER_TO_PRECOMPILE})
target_precompile_headers(test_solver PRIVATE ${HEADER_TO_PRECOMPILE})
