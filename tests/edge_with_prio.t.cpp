#include <gmock/gmock.h>

#include "../src/utils/edge_with_prio.h"

namespace testing {
namespace test_edge_with_prio {
    using k_SPwLO::EdgeWithPrio;
    using k_SPwLO::Map;
    class TestEdgeWithPrioFixture : public Test {
    public:
        void SetUp() override
        {
            std::string map_file_path = "../data/map_example.txt";
            map = new Map(map_file_path);
        }
        void TearDown() override
        {
            delete map;
        }
        Map* map;
    };

    TEST_F(TestEdgeWithPrioFixture, testEdgeInitialization)
    {
        EdgeWithPrio edge_with_prio1 { 10, 19, *map };
        EXPECT_EQ(edge_with_prio1.e == std::make_pair(10, 19), true);
        EXPECT_EQ(edge_with_prio1.prio, 4);
        EdgeWithPrio edge_with_prio2 { 9, 17, *map };
        EXPECT_EQ(edge_with_prio2.e == std::make_pair(9, 17), true);
        EXPECT_EQ(edge_with_prio2.prio, 0);
    }

    TEST_F(TestEdgeWithPrioFixture, testOperatorEqual)
    {
        EdgeWithPrio edge_with_prio1 { 10, 19, *map };
        EdgeWithPrio edge_with_prio2 { edge_with_prio1 };
        EdgeWithPrio edge_with_prio3 { edge_with_prio1 };
        edge_with_prio3.prio = -1;
        EdgeWithPrio edge_with_prio4 { edge_with_prio1 };
        edge_with_prio4.e.second = -1;
        EXPECT_EQ(edge_with_prio1 == edge_with_prio2, true);
        EXPECT_EQ(edge_with_prio1 == edge_with_prio3, true);
        EXPECT_EQ(edge_with_prio1 == edge_with_prio4, false);
    }

    TEST_F(TestEdgeWithPrioFixture, testOperatorLess)
    {
        EdgeWithPrio edge_with_prio1 { 10, 19, *map };
        EdgeWithPrio edge_with_prio2 { edge_with_prio1 };
        edge_with_prio2.prio++;
        EdgeWithPrio edge_with_prio3 { edge_with_prio1 };
        edge_with_prio3.e.second++;
        EXPECT_EQ(edge_with_prio1 < edge_with_prio2, true);
        EXPECT_EQ(edge_with_prio1 < edge_with_prio3, true);
    }
}
}