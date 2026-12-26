#include "../src/container/shortest_path_tree.h"

#include <gtest/gtest.h>

#include <memory>

#include "../src/map/map.h"

namespace k_spwlo::test_shortest_path_tree {
class TestShortestPathTreeFixture : public testing::Test {
public:
    // 每例重新加载示例图以隔离过滤状态。
    void SetUp() override {
        map_ = std::make_unique<Map>();
        map_->loadMapFromFile(KSP_DATA_DIR "/map_example.txt");
    }

public:
    // 当前测试独占的地图。
    std::unique_ptr<MapInterface> map_;
    // 正向根、反向根和中间节点。
    NodeID src_id_{0}, dst_id_{45}, middle_{28};
};

// 从源点建树，非法节点返回空路径。
TEST_F(TestShortestPathTreeFixture, testTreeFromSrc) {
    ShortestPathTree tree{src_id_, true, *map_};
    EXPECT_NEAR(tree.getCostOfNode(middle_), 3.0, 0.001);
    Path expected_path{std::deque<NodeID>{0, 10, 19, 28}, *map_};
    EXPECT_EQ(tree.getPathOfNode(middle_) == expected_path, true);
    NodeID invalid_node{-666666};
    EXPECT_NEAR(tree.getCostOfNode(invalid_node), -1.0, 0.001);
    EXPECT_EQ(tree.getPathOfNode(invalid_node).empty(), true);
}

// 从目标反向建树，回溯保持原图方向。
TEST_F(TestShortestPathTreeFixture, testTreeFromDst) {
    ShortestPathTree tree{dst_id_, false, *map_};
    EXPECT_NEAR(tree.getCostOfNode(middle_), 2.0, 0.001);
    Path expected_path{std::deque<NodeID>{28, 37, 45}, *map_};
    EXPECT_EQ(tree.getPathOfNode(middle_) == expected_path, true);
}

// 即使后缀全为整数，外部小数前缀与整段相加也可能高估。
TEST_F(TestShortestPathTreeFixture, FractionalPrefixBound) {
    const ShortestPathTree tree(dst_id_, false, *map_);
    constexpr double PREFIX = 0.18;
    const double stepwise = (PREFIX + map_->getEdgeCost(28, 37)) + map_->getEdgeCost(37, 45);
    ASSERT_GT(PREFIX + tree.getCostOfNode(middle_), stepwise);
    EXPECT_LE(tree.lowerBound(middle_, PREFIX), stepwise);
    EXPECT_EQ(tree.lowerBound(middle_, PREFIX), PREFIX);
}

// 前缀为二的五十三次方时，两次加一都会舍回原值。
TEST_F(TestShortestPathTreeFixture, LargePrefixBound) {
    const ShortestPathTree tree(dst_id_, false, *map_);
    constexpr double PREFIX = 0x1p53;
    const double stepwise = (PREFIX + map_->getEdgeCost(28, 37)) + map_->getEdgeCost(37, 45);
    ASSERT_EQ(stepwise, PREFIX);
    EXPECT_LE(tree.lowerBound(middle_, PREFIX), stepwise);
    EXPECT_EQ(tree.lowerBound(middle_, PREFIX), PREFIX);
}

// 安全上限本身可加树距离，紧邻的小数和超上限整数只取前缀。
TEST_F(TestShortestPathTreeFixture, IntegerPrefixBoundary) {
    const ShortestPathTree tree(dst_id_, false, *map_);
    constexpr double LIMIT = 0x1p52;
    ASSERT_EQ(tree.getCostOfNode(middle_), 2);
    for (double prefix : {0.0, 7.0, LIMIT - 1, LIMIT}) {
        EXPECT_EQ(tree.lowerBound(middle_, prefix), prefix + 2);
    }
    for (double prefix : {LIMIT - 0.5, LIMIT + 1}) {
        EXPECT_EQ(tree.lowerBound(middle_, prefix), prefix);
    }
}
}
