#include "../src/map/map.h"
#include "../src/util/edge_with_prio.h"
#include "gtest/gtest.h"

namespace k_SPwLO::test_edge_with_prio {
class TestEdgeWithPrioFixture : public testing::Test {
public:
    void SetUp() override
    {
        map_ = std::unique_ptr<MapInterface>(new Map());
        map_->loadMapFromFile("../data/map_example.txt");
    }

public:
    std::unique_ptr<MapInterface> map_;
};

TEST_F(TestEdgeWithPrioFixture, testEdgeInitialization)
{
    EdgeWithPrio edge_with_prio1 { 10, 19, *map_ };
    EXPECT_TRUE(edge_with_prio1.e == std::make_pair(10, 19));
    EXPECT_EQ(edge_with_prio1.prio, 2);
    EdgeWithPrio edge_with_prio2 { 9, 17, *map_ };
    EXPECT_TRUE(edge_with_prio2.e == std::make_pair(9, 17));
    EXPECT_EQ(edge_with_prio2.prio, 0);
}

TEST_F(TestEdgeWithPrioFixture, testOperatorEqual)
{
    EdgeWithPrio edge_with_prio1 { 10, 19, *map_ };
    EdgeWithPrio edge_with_prio2 { edge_with_prio1 };
    EdgeWithPrio edge_with_prio3 { edge_with_prio1 };
    edge_with_prio3.prio = -1;
    EdgeWithPrio edge_with_prio4 { edge_with_prio1 };
    edge_with_prio4.e.second = -1;
    EXPECT_TRUE(edge_with_prio1 == edge_with_prio2);
    EXPECT_TRUE(edge_with_prio1 == edge_with_prio3);
    EXPECT_FALSE(edge_with_prio1 == edge_with_prio4);
}

TEST_F(TestEdgeWithPrioFixture, testOperatorLess)
{
    EdgeWithPrio edge_with_prio1 { 10, 19, *map_ };
    EdgeWithPrio edge_with_prio2 { edge_with_prio1 };
    edge_with_prio2.prio++;
    EdgeWithPrio edge_with_prio3 { edge_with_prio1 };
    edge_with_prio3.e.second++;
    EXPECT_TRUE(edge_with_prio1 < edge_with_prio2);
    EXPECT_TRUE(edge_with_prio1 < edge_with_prio3);
}
}