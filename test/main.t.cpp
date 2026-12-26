#include <gtest/gtest.h>

#include "../src/util/logger/logger.hpp"

// 转发测试过滤参数，返回测试框架退出码。
int main(int argc, char** argv) {
    auto logger = createDefaultLogger("test", "../log");
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
