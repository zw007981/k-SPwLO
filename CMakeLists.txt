cmake_minimum_required(VERSION 3.16)
project(k-SPwLO)
set(CMAKE_CXX_STANDARD 17)

# 开启缓存预编译。
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
  message(STATUS "在k-SPwLO中开启缓存预编译。")
  set_property(GLOBAL PROPERTY RULE_LAUNCH_COMPILE ccache)
  set_property(GLOBAL PROPERTY RULE_LAUNCH_LINK ccache)
endif()

# 运行基于k-SPwLO的路径规划求解器。
# =================================================================用到的库。
find_package(Boost REQUIRED)
set(EXTERNAL_LIB ${Boost_LIBRARIES} pthread)
# =================================================================源文件。
file(GLOB_RECURSE SRC_FILE CONFIGURE_DEPENDS "src/*.cpp")
get_filename_component(abs_path_main ${CMAKE_SOURCE_DIR}/src/main.cpp ABSOLUTE)
list(REMOVE_ITEM SRC_FILE "${abs_path_main}")
# =================================================================生成可执行文件。
add_executable(run_solver src/main.cpp ${SRC_FILE})
target_link_libraries(run_solver ${EXTERNAL_LIB})

# 运行单元测试。
find_package(GTest)
if(GTest_FOUND)
    enable_testing()
    include(GoogleTest)
    file(GLOB_RECURSE TEST_FILE CONFIGURE_DEPENDS "test/*.t.cpp")
    add_executable(test_solver ${TEST_FILE} ${SRC_FILE})
    target_link_libraries(test_solver ${EXTERNAL_LIB} gtest gmock)
    gtest_discover_tests(test_solver XML_OUTPUT_DIR
                       ${CMAKE_CURRENT_BINARY_DIR}/Testing)
else(GTest_FOUND)
    message(WARNING "Unable to find GTest!")
endif(GTest_FOUND)
