#include "../src/util/path.h"

#include <gtest/gtest.h>

#include <memory>

#include "../src/map/map.h"

namespace k_spwlo::test_path {
class TestPathFixture : public testing::Test {
public:
    // 每例重新加载示例图以隔离过滤状态。
    void SetUp() override {
        map_ = std::make_unique<Map>();
        map_->loadMapFromFile(KSP_DATA_DIR "/map_example.txt");
        path_ = std::make_unique<Path>(std::deque<k_spwlo::NodeID>{1, 2, 3, 4}, *map_);
    }

public:
    // 每例独占的地图，供路径缓存与连通性断言使用。
    std::unique_ptr<MapInterface> map_;
    // 共享的初始路径。
    std::unique_ptr<Path> path_;
};

// 构造非空与空路径，核对边索引和真实代价。
TEST_F(TestPathFixture, testInitPath) {
    EXPECT_EQ(path_->size(), 4);
    EXPECT_EQ(path_->empty(), false);
    EXPECT_NEAR(path_->getCost(), 3.0, 0.001);
    EXPECT_NEAR(path_->heuristic_cost_, path_->getCost(), 0.001);
    EXPECT_EQ((path_->nodes_ == std::deque<k_spwlo::NodeID>{1, 2, 3, 4}), true);
    EXPECT_EQ(path_->edge_to_wgt_.size(), 3);
    for (const auto& [edge, weight] : path_->edge_to_wgt_) {
        EXPECT_NEAR(weight, 1.0, 0.001);
    }
    EXPECT_EQ(path_->back(), 4);
    EXPECT_EQ(path_->containsEdge(std::make_pair(1, 2)), true);
    EXPECT_EQ(path_->containsEdge(std::make_pair(2, 3)), true);
    EXPECT_EQ(path_->containsEdge(std::make_pair(3, 4)), true);
    Path empty_path;
    EXPECT_EQ(empty_path.size(), 0);
    EXPECT_EQ(empty_path.empty(), true);
    EXPECT_NEAR(empty_path.getCost(), 0.0, 0.001);
    EXPECT_NEAR(empty_path.heuristic_cost_, empty_path.getCost(), 0.001);
    EXPECT_EQ((empty_path.nodes_ == std::deque<k_spwlo::NodeID>{}), true);
    EXPECT_EQ(empty_path.edge_to_wgt_.size(), 0);
    EXPECT_EQ(empty_path.back(), -1);
}

// 复制路径须完整保留节点和边权。
TEST_F(TestPathFixture, testInitPathUsingAnotherPath) {
    Path new_path{*path_};
    EXPECT_EQ(new_path.size(), 4);
    EXPECT_NEAR(new_path.getCost(), 3.0, 0.001);
    EXPECT_NEAR(new_path.heuristic_cost_, new_path.getCost(), 0.001);
    EXPECT_EQ((new_path.nodes_ == std::deque<k_spwlo::NodeID>{1, 2, 3, 4}), true);
    EXPECT_EQ(new_path.edge_to_wgt_.size(), 3);
    for (const auto& [edge, weight] : new_path.edge_to_wgt_) {
        EXPECT_NEAR(weight, 1.0, 0.001);
    }
}

// 检查原地追加及生成副本两种方式。
TEST_F(TestPathFixture, testEmplaceBack) {
    std::optional<Path> new_path = path_->emplaceBackToGenerateNewPath(5, *map_);
    EXPECT_EQ((new_path.value().nodes_ == std::deque<k_spwlo::NodeID>{1, 2, 3, 4, 5}), true);
    EXPECT_NEAR(new_path.value().getCost(), 4.0, 0.001);
    EXPECT_NEAR(new_path.value().heuristic_cost_, new_path.value().getCost(), 0.001);
    path_->emplaceBack(12, *map_);
    EXPECT_EQ((path_->nodes_ == std::deque<k_spwlo::NodeID>{1, 2, 3, 4, 12}), true);
    EXPECT_NEAR(path_->cost_, 4.0, 0.001);
}

// 缺边和重复节点都应拒绝。
TEST_F(TestPathFixture, testEmplaceBackAnInvalidNode) {
    EXPECT_THROW(path_->emplaceBack(10, *map_), std::invalid_argument);
    std::optional<Path> new_path = path_->emplaceBackToGenerateNewPath(4, *map_);
    EXPECT_EQ(new_path.has_value(), false);
}

// 首节点不产生边，代价为零。
TEST_F(TestPathFixture, testEmplaceBackForEmptyPath) {
    Path empty_path;
    EXPECT_EQ(empty_path.empty(), true);
    std::optional<Path> new_path = empty_path.emplaceBackToGenerateNewPath(1, *map_);
    EXPECT_EQ(new_path.value().nodes_, std::deque<k_spwlo::NodeID>{1});
    EXPECT_EQ(new_path.value().edge_to_wgt_.empty(), true);
    EXPECT_NEAR(new_path.value().getCost(), 0.0, 0.001);
    EXPECT_NEAR(new_path.value().heuristic_cost_, new_path.value().getCost(), 0.001);
    empty_path.emplaceBack(1, *map_);
    EXPECT_EQ(empty_path.nodes_, std::deque<k_spwlo::NodeID>{1});
    EXPECT_EQ(empty_path.edge_to_wgt_.empty(), true);
    EXPECT_NEAR(empty_path.getCost(), 0.0, 0.001);
    EXPECT_NEAR(empty_path.heuristic_cost_, empty_path.getCost(), 0.001);
}

// 拼接只合并公共端点，断开时抛出异常。
TEST_F(TestPathFixture, testAppend) {
    Path path1{std::deque<k_spwlo::NodeID>{10, 0, 1}, *map_};
    path1.append(*path_, *map_);
    Path path1_{std::deque<k_spwlo::NodeID>{10, 0, 1, 2, 3, 4}, *map_};
    EXPECT_EQ(path1 == path1_, true);
    EXPECT_NEAR(path1.getCost(), 5.0, 0.001);
    Path path2;
    path2.append(*path_, *map_);
    Path path2_{std::deque<k_spwlo::NodeID>{1, 2, 3, 4}, *map_};
    EXPECT_EQ(path2 == path2_, true);
    EXPECT_NEAR(path2.getCost(), 3.0, 0.001);
    Path path3;
    path_->append(path3, *map_);
    Path path3_{std::deque<k_spwlo::NodeID>{1, 2, 3, 4}, *map_};
    EXPECT_EQ(*path_ == path3_, true);
    EXPECT_NEAR(path_->getCost(), 3.0, 0.001);
    Path path4{std::deque<k_spwlo::NodeID>{10, 0}, *map_};
    EXPECT_THROW(path4.append(*path_, *map_), std::invalid_argument);
}

// 设置较大估价后仍应保留真实代价。
TEST_F(TestPathFixture, testSetHeuristicCost) {
    EXPECT_NEAR(path_->heuristic_cost_, 3, 0.001);
    path_->setHeuristicCost(233.0);
    EXPECT_NEAR(path_->heuristic_cost_, 233.0, 0.001);
}

// 参考路径为单点时使用零分母哨兵。
TEST_F(TestPathFixture, testGetSimilarity) {
    Path another_path1{std::deque<k_spwlo::NodeID>{3, 4, 12, 13, 14}, *map_},
        another_path2{std::deque<k_spwlo::NodeID>{1}, *map_};
    double similarity1 = path_->getSimilarity(another_path1);
    EXPECT_NEAR(similarity1, 0.25, 0.001);
    double similarity2 = path_->getSimilarity(another_path2);
    EXPECT_NEAR(similarity2, -1.0, 0.001);
}

// 估价变化应影响堆序。
TEST_F(TestPathFixture, testOperators) {
    Path new_path(*path_);
    EXPECT_EQ(new_path == *path_, true);
    path_->emplaceBack(5, *map_);
    EXPECT_EQ(new_path < *path_, true);
    new_path.setHeuristicCost(10.0);
    EXPECT_EQ(*path_ < new_path, true);
}

// 真实代价和每一维重叠共同决定比较结果。
TEST_F(TestPathFixture, testLessThanPLO) {
    Path solution1{std::deque<k_spwlo::NodeID>{2, 3, 4, 5, 13}, *map_},
        solution2{std::deque<k_spwlo::NodeID>{2, 3, 4, 12, 13}, *map_};
    std::vector<Path> solution = std::vector<Path>{solution1, solution2};
    // l(path_) > l(path1)
    Path path1{std::deque<k_spwlo::NodeID>{2, 3, 4}, *map_};
    EXPECT_EQ(path_->lessThanPLO(path1, solution), false);
    // Sim(path_, p) > l(path2, p)
    Path path2{std::deque<k_spwlo::NodeID>{10, 0, 1, 2, 3}, *map_};
    EXPECT_EQ(path_->lessThanPLO(path2, solution), false);
    // path_ < P_LO path3
    Path path3{std::deque<k_spwlo::NodeID>{2, 3, 4, 5, 13, 14}, *map_};
    EXPECT_EQ(path_->lessThanPLO(path3, solution), true);
}
}
