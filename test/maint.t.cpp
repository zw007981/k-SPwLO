#include <gmock/gmock.h>

#include "../src/util/logger/logger.hpp"

int main(int argc, char** argv)
{
    auto logger = createDefaultLogger("test", "../log");
    testing::InitGoogleMock(&argc, argv);
    return RUN_ALL_TESTS();
}