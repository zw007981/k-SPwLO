#include "../src/solver/base_solver.h"

#include <easylogging++.h>
#include <gtest/gtest.h>

#include "../src/map/map.h"

namespace k_spwlo::test_base_solver {
class SolverForTest : public BaseSolver {
public:
    // 直接暴露待测谓词。
    using BaseSolver::CheckInput;
    using BaseSolver::Dominates;
    using BaseSolver::RemoveInvalidPath;
};

class TestBaseSolverFixture : public testing::Test {
public:
    // 每例重新加载示例图以隔离过滤状态。
    void SetUp() override {
        map_ = std::make_unique<Map>();
        map_->loadMapFromFile(KSP_DATA_DIR "/map_example.txt");
        bench_path0_ = Path(std::deque<NodeID>{28, 37, 45, 53, 64, 74}, *map_);
        bench_path1_ = Path(std::deque<NodeID>{28, 37, 45, 53, 54, 65, 75, 74}, *map_);
        solution_ = Solution({bench_path0_, bench_path1_});
    }

public:
    // 当前测试独占的地图。
    std::unique_ptr<MapInterface> map_;
    // 两条参考路径。
    Path bench_path0_, bench_path1_;
    // 用于重叠及支配检查的已选集合。
    Solution solution_;
};

// 合法参数通过，非法端点、数量和阈值抛异常。
TEST_F(TestBaseSolverFixture, testCheckInput) {
    NodeID src_node{1}, invalid_src_node{-1};
    NodeID tgt_node{44}, invalid_tgt_node{44444444};
    int k{4}, invalid_k{-1};
    double theta{0.3}, invalid_theta{-0.4444};
    auto query = Query(src_node, tgt_node, k, theta);
    LOG(INFO) << query.getInfoInStr(*map_);
    EXPECT_NO_THROW(SolverForTest::CheckInput(query, *map_));
    EXPECT_ANY_THROW(SolverForTest::CheckInput(Query(invalid_src_node, tgt_node, k, theta), *map_));
    EXPECT_ANY_THROW(SolverForTest::CheckInput(Query(src_node, invalid_tgt_node, k, theta), *map_));
    EXPECT_ANY_THROW(SolverForTest::CheckInput(Query(src_node, tgt_node, invalid_k, theta), *map_));
    EXPECT_ANY_THROW(SolverForTest::CheckInput(Query(src_node, tgt_node, k, invalid_theta), *map_));
}

// 阈值两侧的候选必须对全部结果分别判断。
TEST_F(TestBaseSolverFixture, testOverlap) {
    auto new_path0 = Path(std::deque<NodeID>{28, 37, 45, 53, 64, 63, 73, 74}, *map_);
    auto new_path1 = Path(std::deque<NodeID>{28, 37, 45, 46, 54, 65, 75, 74}, *map_);
    auto similarity00{new_path0.getSimilarity(bench_path0_)},
        similarity01{new_path0.getSimilarity(bench_path1_)},
        similarity10{new_path1.getSimilarity(bench_path0_)},
        similarity11{new_path1.getSimilarity(bench_path1_)};
    // 同时检查全部结果。
    EXPECT_TRUE(SolverForTest::Accepts(new_path0, solution_,
                                       std::max(similarity00, similarity01) + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::Accepts(new_path0, solution_,
                                        std::max(similarity00, similarity01) - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::Accepts(new_path1, solution_,
                                       std::max(similarity10, similarity11) + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::Accepts(new_path1, solution_,
                                        std::max(similarity10, similarity11) - DOUBLE_EPS));
    // 分别检查每个阈值两侧。
    EXPECT_TRUE(SolverForTest::Accepts(new_path0, bench_path0_, similarity00 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::Accepts(new_path0, bench_path0_, similarity00 - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::Accepts(new_path0, bench_path1_, similarity01 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::Accepts(new_path0, bench_path1_, similarity01 - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::Accepts(new_path1, bench_path0_, similarity10 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::Accepts(new_path1, bench_path0_, similarity10 - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::Accepts(new_path1, bench_path1_, similarity11 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::Accepts(new_path1, bench_path1_, similarity11 - DOUBLE_EPS));
}

// 不同末端或不可比的前缀不能互相支配。
TEST_F(TestBaseSolverFixture, testDominance) {
    auto path = Path(std::deque<NodeID>{28, 37, 45, 53, 64, 63, 73, 74}, *map_);
    auto path1 = Path(std::deque<NodeID>{28, 37, 45, 53, 64}, *map_);
    auto path2 = Path(std::deque<NodeID>{28, 37, 45, 53, 52, 51, 62, 63, 73, 74}, *map_);
    EXPECT_FALSE(SolverForTest::Dominates(path, path1, solution_));
    EXPECT_FALSE(SolverForTest::Dominates(path, path2, solution_));
}

// 完整路径堆过滤后允许全部耗尽。
TEST_F(TestBaseSolverFixture, testRemoveInvalidPath) {
    auto is_short = [](const Path& path) { return path.size() <= 6; };
    auto queue0 = buildMinDHeap<Path>(2, solution_);
    SolverForTest::RemoveInvalidPath(queue0, is_short);
    EXPECT_EQ(queue0.size(), 1);
    auto other_endpoint = [](const Path& path) { return path.back() != 74; };
    auto queue1 = buildMinDHeap<Path>(2, solution_);
    SolverForTest::RemoveInvalidPath(queue1, other_endpoint);
    EXPECT_EQ(queue1.size(), 0);
}
}
