#include <gmock/gmock.h>

#include "../src/map/map.h"

namespace testing {
namespace test_map {
    using k_SPwLO::Map;
    using k_SPwLO::Position;
    class TestMapFixture : public Test {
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

    TEST_F(TestMapFixture, testGraphOfMap)
    {
        EXPECT_EQ(boost::num_vertices(map->graph), 185);
        EXPECT_EQ(boost::num_edges(map->graph), 528);
        auto [ed_0_1, is_exist_0_1] = boost::edge(0, 1, map->graph);
        auto [ed_1_0, is_exist_1_0] = boost::edge(1, 0, map->graph);
        auto [ed_0_2, is_exist_0_2] = boost::edge(0, 2, map->graph);
        auto [ed_2_0, is_exist_2_0] = boost::edge(2, 0, map->graph);
        EXPECT_EQ(is_exist_0_1, true);
        EXPECT_EQ(is_exist_1_0, true);
        EXPECT_EQ(is_exist_0_2, false);
        EXPECT_EQ(is_exist_2_0, false);
    }

    TEST_F(TestMapFixture, testGetNodePosFromID)
    {
        Position node_pos_10 = map->getNodePosFromID(10);
        EXPECT_NEAR(node_pos_10.x, 1.0, 0.001);
        EXPECT_NEAR(node_pos_10.y, 2.0, 0.001);
        Position node_pos_invalid = map->getNodePosFromID(-10);
        EXPECT_NEAR(node_pos_invalid.x, 0.0, 0.001);
        EXPECT_NEAR(node_pos_invalid.y, 0.0, 0.001);
    }

    TEST_F(TestMapFixture, testGetWeightOfEdge)
    {
        // 0:[0,2] --> 10:[1,2]
        double weight_0_10 = map->getWeightOfEdge(0, 10);
        EXPECT_NEAR(weight_0_10, 1.0, 0.001);
        k_SPwLO::Edge edge_10_0 { 10, 0 };
        double weight_10_0 = map->getWeightOfEdge(edge_10_0);
        EXPECT_NEAR(weight_10_0, weight_0_10, 0.001);
        // 0:[0,2] --> 2:[0,4]
        double weight_0_2 = map->getWeightOfEdge(0, 2);
        EXPECT_NEAR(weight_0_2, -1.0, 0.001);
    }

    TEST_F(TestMapFixture, testTryToLoadMapFileNotExist)
    {
        std::string map_file_path_not_exist = "map_file_not_exist.txt";
        EXPECT_THROW(new Map(map_file_path_not_exist), std::invalid_argument);
    }
}
}