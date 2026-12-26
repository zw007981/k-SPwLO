#include "../src/util/edge_with_prio.h"

#include <gtest/gtest.h>

#include "../src/map/map.h"
#include "weighted_graph_fixture.hpp"

namespace k_spwlo::test_edge_with_prio {
class TestEdgeWithPrioFixture : public testing::Test {
public:
    // 每例重新加载示例图以隔离过滤状态。
    void SetUp() override {
        map_ = std::make_unique<Map>();
        map_->loadMapFromFile(KSP_DATA_DIR "/map_example.txt");
    }

public:
    // 当前测试独占的地图。
    std::unique_ptr<MapInterface> map_;
};

// 检查有向边的局部最短路通过次数。
TEST_F(TestEdgeWithPrioFixture, testEdgeInitialization) {
    EdgeWithPrio edge_with_prio1{10, 19, *map_};
    EXPECT_TRUE(edge_with_prio1.edge_ == std::make_pair(10, 19));
    EXPECT_EQ(edge_with_prio1.prio_, 4);
    // 并列时较小节点编号先出队，锁定六个局部点对。
    for (int source : {0, 11}) {
        for (int target : {18, 28}) {
            EXPECT_EQ(AStarSolver::FindPath(source, target, *map_),
                      (std::deque<int>{source, 10, 19, target}));
        }
    }
    EXPECT_EQ(AStarSolver::FindPath(0, 20, *map_), (std::deque<int>{0, 1, 11, 20}));
    EXPECT_EQ(AStarSolver::FindPath(11, 20, *map_), (std::deque<int>{11, 20}));
    EdgeWithPrio edge_with_prio2{9, 17, *map_};
    EXPECT_TRUE(edge_with_prio2.edge_ == std::make_pair(9, 17));
    EXPECT_EQ(edge_with_prio2.prio_, 0);
}

// 相同端点的边身份不受优先级变化影响。
TEST_F(TestEdgeWithPrioFixture, testOperatorEqual) {
    EdgeWithPrio edge_with_prio1{10, 19, *map_};
    EdgeWithPrio edge_with_prio2{edge_with_prio1};
    EdgeWithPrio edge_with_prio3{edge_with_prio1};
    ++edge_with_prio3.prio_;
    EdgeWithPrio edge_with_prio4{edge_with_prio1};
    edge_with_prio4.edge_.second = -1;
    EXPECT_TRUE(edge_with_prio1 == edge_with_prio2);
    EXPECT_TRUE(edge_with_prio1 == edge_with_prio3);
    EXPECT_FALSE(edge_with_prio1 == edge_with_prio4);
}

// 相同优先级按有向端点编号排序。
TEST_F(TestEdgeWithPrioFixture, testOperatorLess) {
    EdgeWithPrio edge_with_prio1{10, 19, *map_};
    EdgeWithPrio edge_with_prio2{edge_with_prio1};
    edge_with_prio2.prio_++;
    EdgeWithPrio edge_with_prio3{edge_with_prio1};
    edge_with_prio3.edge_.second++;
    EXPECT_TRUE(edge_with_prio1 < edge_with_prio2);
    EXPECT_TRUE(edge_with_prio1 < edge_with_prio3);
}
}

namespace k_spwlo::test_graph {
// 同一对象重算不累加，优先级应随过滤后的局部图变化。
TEST(EdgeWithPrio, Recompute) {
    WeightedGraph graph(fixture(1));
    EXPECT_EQ(EdgeWithPrio(0, 3, graph).prio_, 0);
    EXPECT_EQ(EdgeWithPrio(5, 6, graph).prio_, 0);
    EdgeWithPrio middle(3, 5, graph);
    EXPECT_EQ(middle.prio_, 3);
    middle.calPriority(graph);
    EXPECT_EQ(middle.prio_, 3);
    graph.removeEdge(3, 5);
    middle.calPriority(graph);
    EXPECT_EQ(middle.prio_, 0);
    WeightedGraph bridge(fixture(6));
    EXPECT_EQ(EdgeWithPrio(1, 2, bridge).prio_, 4);
}
}
