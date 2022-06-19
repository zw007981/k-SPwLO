#include <memory>

#include "../src/container/shortest_path_tree.h"
#include "../src/map/map.h"
#include "gtest/gtest.h"

namespace k_SPwLO::test_shortest_path_tree {
class TestShortestPathTreeFixture : public testing::Test {
public:
    void SetUp() override
    {
        map_ = std::unique_ptr<MapInterface>(new Map());
        map_->loadMapFromFile("../data/map_example.txt");
    }

public:
    std::unique_ptr<MapInterface> map_;
    NodeID src_id { 0 }, dst_id { 45 }, n { 28 };
};

TEST_F(TestShortestPathTreeFixture, testTreeFromSrc)
{
    ShortestPathTree tree { src_id, true, *map_ };
    EXPECT_NEAR(tree.getCostOfNode(n), 3.0, 0.001);
    Path expected_path { std::deque<NodeID> { 0, 10, 19, 28 }, *map_ };
    EXPECT_EQ(tree.getPathOfNode(n) == expected_path, true);
    NodeID invalid_node { -666666 };
    EXPECT_NEAR(tree.getCostOfNode(invalid_node), -1.0, 0.001);
    EXPECT_EQ(tree.getPathOfNode(invalid_node).empty(), true);
}

TEST_F(TestShortestPathTreeFixture, testTreeFromDst)
{
    ShortestPathTree tree { dst_id, false, *map_ };
    EXPECT_NEAR(tree.getCostOfNode(n), 2.0, 0.001);
    Path expected_path { std::deque<NodeID> { 28, 37, 45 }, *map_ };
    EXPECT_EQ(tree.getPathOfNode(n) == expected_path, true);
}
}