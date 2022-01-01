#include <gmock/gmock.h>

#include "../src/solver/Dijkstra_solver.h"

namespace testing {
namespace test_Dijkstra_solver {
    using k_SPwLO::DijkstraSolver;
    using k_SPwLO::Map;
    class TestDijkstraSolverFixture : public Test {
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

    TEST_F(TestDijkstraSolverFixture, testFindPath)
    {
        k_SPwLO::Path path = DijkstraSolver::findPath(0, 30, *map);
        EXPECT_EQ((path.nodes == std::deque<k_SPwLO::NodeID> { 0, 10, 11, 20, 21, 30 }), true);
        EXPECT_EQ(path.edge_to_weight.size(), 5);
        EXPECT_NEAR(path.cost, 5.0, 0.001);
    }

    TEST_F(TestDijkstraSolverFixture, testFindPathWhenSrcEqualDst)
    {
        k_SPwLO::Path path = DijkstraSolver::findPath(1, 1, *map);
        EXPECT_EQ((path.nodes == std::deque<k_SPwLO::NodeID> { 1 }), true);
        EXPECT_EQ(path.edge_to_weight.size(), 0);
        EXPECT_NEAR(path.cost, 0.0, 0.001);
    }

    TEST_F(TestDijkstraSolverFixture, testTryToFindPathInvalid)
    {
        EXPECT_THROW(DijkstraSolver::findPath(0, boost::num_vertices(map->graph), *map), std::invalid_argument);
    }
}
}