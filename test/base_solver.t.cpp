#include "../src/map/map.h"
#include "../src/solver/base_solver.h"
#include "gtest/gtest.h"

namespace k_SPwLO::test_base_solver {
class SolverForTest : public BaseSolver {
public:
    // 检测输入的合法性，如果不合法则抛出异常。
    static void checkInput(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map)
    {
        BaseSolver::checkInput(src_node, tgt_node, k, theta, map);
    }
    // 将输入信息打印到日志中。
    static void printInputInfo(NodeID src_node, NodeID tgt_node, int k, double theta, const MapInterface& map)
    {
        BaseSolver::printInputInfo(src_node, tgt_node, k, theta, map);
    }
    // 检查path是否符合Lemma2，即与已有solution的相似度必须都小于theta。
    static bool checkLemma2(const Path& path, const Solution& solution, double theta)
    {
        return BaseSolver::checkLemma2(path, solution, theta);
    }
    // 检查path是否符合Lemma2，即与newly recommended path的相似度必须小于theta。
    static bool checkLemma2(const Path& path, const Path& newly_rec_path, double theta)
    {
        return BaseSolver::checkLemma2(path, newly_rec_path, theta);
    }
    // 检查lhs是否符合Lemma3，即lhs < solution rhs。
    static bool checkLemma3(const Path& lhs, const Path& rhs, const Solution& solution)
    {
        return BaseSolver::checkLemma3(lhs, rhs, solution);
    }
    // 移除queue中不符合isValid函数的路径。
    template <typename T, typename TFunc>
    static void removeInvalidPath(T& queue, TFunc&& isValid)
    {
        BaseSolver::removeInvalidPath(queue, isValid);
    }
};

class TestBaseSolverFixture : public testing::Test {
public:
    void SetUp() override
    {
        map_ = std::unique_ptr<MapInterface>(new Map());
        map_->loadMapFromFile("../data/map_example.txt");
        bench_path0_ = Path(std::deque<NodeID> { 28, 37, 45, 53, 64, 74 }, *map_),
        bench_path1_ = Path(std::deque<NodeID> { 28, 37, 45, 53, 54, 65, 75, 74 }, *map_);
        solution_ = Solution({ bench_path0_, bench_path1_ });
    }

public:
    std::unique_ptr<MapInterface> map_;
    Path bench_path0_, bench_path1_;
    Solution solution_;
};

TEST_F(TestBaseSolverFixture, testCheckInput)
{
    NodeID src_node { 1 }, invalid_src_node { -1 };
    NodeID tgt_node { 44 }, invalid_tgt_node { 44444444 };
    int k { 4 }, invalid_k { -1 };
    double theta { 0.3 }, invalid_theta { -0.4444 };
    SolverForTest::printInputInfo(src_node, tgt_node, k, theta, *map_);
    EXPECT_NO_THROW(SolverForTest::checkInput(src_node, tgt_node, k, theta, *map_));
    EXPECT_ANY_THROW(SolverForTest::checkInput(invalid_src_node, tgt_node, k, theta, *map_));
    EXPECT_ANY_THROW(SolverForTest::checkInput(src_node, invalid_tgt_node, k, theta, *map_));
    EXPECT_ANY_THROW(SolverForTest::checkInput(src_node, tgt_node, invalid_k, theta, *map_));
    EXPECT_ANY_THROW(SolverForTest::checkInput(src_node, tgt_node, k, invalid_theta, *map_));
}

TEST_F(TestBaseSolverFixture, testCheckLemma2)
{
    auto new_path0 = Path(std::deque<NodeID> { 28, 37, 45, 53, 64, 63, 73, 74 }, *map_),
         new_path1 = Path(std::deque<NodeID> { 28, 37, 45, 46, 54, 65, 75, 74 }, *map_);
    auto similarity00 { new_path0.getSimilarity(bench_path0_) },
        similarity01 { new_path0.getSimilarity(bench_path1_) },
        similarity10 { new_path1.getSimilarity(bench_path0_) },
        similarity11 { new_path1.getSimilarity(bench_path1_) };
    // ===============================Compare with solution.
    EXPECT_TRUE(SolverForTest::checkLemma2(new_path0, solution_,
        std::max(similarity00, similarity01) + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::checkLemma2(new_path0, solution_,
        std::max(similarity00, similarity01) - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::checkLemma2(new_path1, solution_,
        std::max(similarity10, similarity11) + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::checkLemma2(new_path1, solution_,
        std::max(similarity10, similarity11) - DOUBLE_EPS));
    // ===============================Compare with each path.
    EXPECT_TRUE(SolverForTest::checkLemma2(new_path0, bench_path0_, similarity00 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::checkLemma2(new_path0, bench_path0_, similarity00 - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::checkLemma2(new_path0, bench_path1_, similarity01 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::checkLemma2(new_path0, bench_path1_, similarity01 - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::checkLemma2(new_path1, bench_path0_, similarity10 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::checkLemma2(new_path1, bench_path0_, similarity10 - DOUBLE_EPS));
    EXPECT_TRUE(SolverForTest::checkLemma2(new_path1, bench_path1_, similarity11 + DOUBLE_EPS));
    EXPECT_FALSE(SolverForTest::checkLemma2(new_path1, bench_path1_, similarity11 - DOUBLE_EPS));
}

TEST_F(TestBaseSolverFixture, testCheckLemma3)
{
    auto path = Path(std::deque<NodeID> { 28, 37, 45, 53, 64, 63, 73, 74 }, *map_),
         path1 = Path(std::deque<NodeID> { 28, 37, 45, 53, 64 }, *map_),
         path2 = Path(std::deque<NodeID> { 28, 37, 45, 53, 52, 51, 62, 63, 73, 74 }, *map_);
    EXPECT_FALSE(SolverForTest::checkLemma3(path, path1, solution_));
    EXPECT_FALSE(SolverForTest::checkLemma3(path, path2, solution_));
}

TEST_F(TestBaseSolverFixture, testRemoveInvalidPath)
{
    auto isValid0 = [](const Path& path) {
        return path.size() <= 6;
    };
    auto queue0 = buildMinDHeap<Path>(2, solution_);
    SolverForTest::removeInvalidPath(queue0, isValid0);
    EXPECT_EQ(queue0.size(), 1);
    auto isValid1 = [](const Path& path) {
        return path.back() != 74;
    };
    auto queue1 = buildMinDHeap<Path>(2, solution_);
    SolverForTest::removeInvalidPath(queue1, isValid1);
    EXPECT_EQ(queue1.size(), 0);
}
}