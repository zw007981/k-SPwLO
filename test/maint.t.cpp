#include "../src/util/logger/logger.hpp"
#include "gtest/gtest.h"

int main(int argc, char** argv)
{
    auto logger = createDefaultLogger("test", "../log");
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}