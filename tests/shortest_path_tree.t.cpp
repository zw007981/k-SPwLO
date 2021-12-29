#include <gmock/gmock.h>

#include <memory>

#include "../src/container/shortest_path_tree.h"

namespace testing {
namespace test_shortest_path_tree {
    using k_SPwLO::Map;
    using k_SPwLO::NodeID;
    using k_SPwLO::Path;
    using k_SPwLO::ShortestPathTree;
    class TestShortestPathTreeFixtrue : public Test {
    public:
        void SetUp() override
        {
            std::string map_file_path = "../data/map_example.txt";
            map = std::make_shared<Map>(map_file_path);
        }
        std::shared_ptr<Map> map;
        NodeID src_id { 0 }, dst_id { 45 }, n { 28 };
    };

    TEST_F(TestShortestPathTreeFixtrue, testTreeFromSrc)
    {
        ShortestPathTree tree { src_id, true, *map };
        EXPECT_NEAR(tree.getCostOfNode(n), 3.0, 0.001);
        Path expected_path { std::deque<NodeID> { 0, 10, 19, 28 }, *map };
        EXPECT_EQ(tree.getPathOfNode(n) == expected_path, true);
        NodeID invalid_node { -666666 };
        EXPECT_NEAR(tree.getCostOfNode(invalid_node), -1.0, 0.001);
        EXPECT_EQ(tree.getPathOfNode(invalid_node).empty(), true);
        int zw = 233;
    }

    TEST_F(TestShortestPathTreeFixtrue, testTreeFromDst)
    {
        ShortestPathTree tree { dst_id, false, *map };
        EXPECT_NEAR(tree.getCostOfNode(n), 2.0, 0.001);
        Path expected_path { std::deque<NodeID> { 28, 37, 45 }, *map };
        EXPECT_EQ(tree.getPathOfNode(n) == expected_path, true);
    }
}
}