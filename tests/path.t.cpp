#include <gmock/gmock.h>

#include "../src/utils/path.h"

namespace testing {
namespace test_path {
    using k_SPwLO::Map;
    using k_SPwLO::Path;
    class TestPathFixture : public Test {
    public:
        void SetUp() override
        {
            std::string map_file_path = "../data/map_example.txt";
            map = new Map(map_file_path);
            path = new Path(std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4 }, *map);
        }
        Map* map;
        Path* path;
    };

    TEST_F(TestPathFixture, testInitializePath)
    {
        EXPECT_EQ(path->size(), 4);
        EXPECT_EQ(path->empty(), false);
        EXPECT_NEAR(path->getCost(), 3.0, 0.001);
        EXPECT_NEAR(path->heuristic_cost, path->getCost(), 0.001);
        EXPECT_EQ((path->nodes == std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4 }), true);
        EXPECT_EQ(path->edge_to_weight.size(), 3);
        for (const auto& [edge, weight] : path->edge_to_weight) {
            EXPECT_NEAR(weight, 1.0, 0.001);
        }
        EXPECT_EQ(path->end(), 4);
        EXPECT_EQ(path->containsEdge(std::make_pair(1, 2)), true);
        EXPECT_EQ(path->containsEdge(std::make_pair(2, 3)), true);
        EXPECT_EQ(path->containsEdge(std::make_pair(3, 4)), true);
        Path empty_path;
        EXPECT_EQ(empty_path.size(), 0);
        EXPECT_EQ(empty_path.empty(), true);
        EXPECT_NEAR(empty_path.getCost(), 0.0, 0.001);
        EXPECT_NEAR(empty_path.heuristic_cost, empty_path.getCost(), 0.001);
        EXPECT_EQ((empty_path.nodes == std::deque<k_SPwLO::NodeID> {}), true);
        EXPECT_EQ(empty_path.edge_to_weight.size(), 0);
        EXPECT_EQ(empty_path.end(), -1);
    }

    TEST_F(TestPathFixture, testInitializePathUsingAnotherPath)
    {
        Path new_path { *path };
        EXPECT_EQ(new_path.size(), 4);
        EXPECT_NEAR(new_path.getCost(), 3.0, 0.001);
        EXPECT_NEAR(new_path.heuristic_cost, new_path.getCost(), 0.001);
        EXPECT_EQ((new_path.nodes == std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4 }), true);
        EXPECT_EQ(new_path.edge_to_weight.size(), 3);
        for (const auto& [edge, weight] : new_path.edge_to_weight) {
            EXPECT_NEAR(weight, 1.0, 0.001);
        }
    }

    TEST_F(TestPathFixture, testEmplaceBack)
    {
        std::optional<Path> new_path = path->emplaceBackToGenerateNewPath(5, *map);
        EXPECT_EQ((new_path.value().nodes == std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4, 5 }), true);
        EXPECT_NEAR(new_path.value().getCost(), 4.0, 0.001);
        EXPECT_NEAR(new_path.value().heuristic_cost, new_path.value().getCost(), 0.001);
        path->emplaceBack(12, *map);
        EXPECT_EQ((path->nodes == std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4, 12 }), true);
        EXPECT_NEAR(path->cost, 4.0, 0.001);
    }

    TEST_F(TestPathFixture, testEmplaceBackAnInvalidNode)
    {
        EXPECT_THROW(path->emplaceBack(10, *map), std::invalid_argument);
        std::optional<Path> new_path = path->emplaceBackToGenerateNewPath(4, *map);
        EXPECT_EQ(new_path.has_value(), false);
    }

    TEST_F(TestPathFixture, testEmplaceBackForEmptyPath)
    {
        Path empty_path;
        EXPECT_EQ(empty_path.empty(), true);
        std::optional<Path> new_path = empty_path.emplaceBackToGenerateNewPath(1, *map);
        EXPECT_EQ(new_path.value().nodes, std::deque<k_SPwLO::NodeID> { 1 });
        EXPECT_EQ(new_path.value().edge_to_weight.empty(), true);
        EXPECT_NEAR(new_path.value().getCost(), 0.0, 0.001);
        EXPECT_NEAR(new_path.value().heuristic_cost, new_path.value().getCost(), 0.001);
        empty_path.emplaceBack(1, *map);
        EXPECT_EQ(empty_path.nodes, std::deque<k_SPwLO::NodeID> { 1 });
        EXPECT_EQ(empty_path.edge_to_weight.empty(), true);
        EXPECT_NEAR(empty_path.getCost(), 0.0, 0.001);
        EXPECT_NEAR(empty_path.heuristic_cost, empty_path.getCost(), 0.001);
    }

    TEST_F(TestPathFixture, testAppend)
    {
        Path path1 { std::deque<k_SPwLO::NodeID> { 10, 0, 1 }, *map };
        path1.append(*path, *map);
        Path path1_ { std::deque<k_SPwLO::NodeID> { 10, 0, 1, 2, 3, 4 }, *map };
        EXPECT_EQ(path1 == path1_, true);
        EXPECT_NEAR(path1.getCost(), 5.0, 0.001);
        Path path2;
        path2.append(*path, *map);
        Path path2_ { std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4 }, *map };
        EXPECT_EQ(path2 == path2_, true);
        EXPECT_NEAR(path2.getCost(), 3.0, 0.001);
        Path path3;
        path->append(path3, *map);
        Path path3_ { std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4 }, *map };
        EXPECT_EQ(*path == path3_, true);
        EXPECT_NEAR(path->getCost(), 3.0, 0.001);
        Path path4 { std::deque<k_SPwLO::NodeID> { 10, 0 }, *map };
        EXPECT_THROW(path4.append(*path, *map), std::invalid_argument);
    }

    TEST_F(TestPathFixture, testSetHeuristicCost)
    {
        EXPECT_NEAR(path->heuristic_cost, 3, 0.001);
        path->setHeuristicCost(233.0);
        EXPECT_NEAR(path->heuristic_cost, 233.0, 0.001);
    }

    TEST_F(TestPathFixture, testGetSimilarity)
    {
        Path another_path1 { std::deque<k_SPwLO::NodeID> { 3, 4, 12, 13, 14 }, *map },
            another_path2 { std::deque<k_SPwLO::NodeID> { 1 }, *map };
        double similarity1 = path->getSimilarity(another_path1);
        EXPECT_NEAR(similarity1, 0.25, 0.001);
        double similarity2 = path->getSimilarity(another_path2);
        EXPECT_NEAR(similarity2, -1.0, 0.001);
    }

    TEST_F(TestPathFixture, testOperators)
    {
        Path new_path(*path);
        EXPECT_EQ(new_path == *path, true);
        path->emplaceBack(5, *map);
        EXPECT_EQ(new_path < *path, true);
        new_path.setHeuristicCost(10.0);
        EXPECT_EQ(*path < new_path, true);
    }

    TEST_F(TestPathFixture, testLessThanPLO)
    {
        Path solution1 { std::deque<k_SPwLO::NodeID> { 2, 3, 4, 5, 13 }, *map },
            solution2 { std::deque<k_SPwLO::NodeID> { 2, 3, 4, 12, 13 }, *map };
        std::vector<Path> solution = std::vector<Path> { solution1, solution2 };
        // l(path) > l(path1)
        Path path1 { std::deque<k_SPwLO::NodeID> { 2, 3, 4 }, *map };
        EXPECT_EQ(path->lessThanPLO(path1, solution), false);
        // Sim(path, p) > l(path2, p)
        Path path2 { std::deque<k_SPwLO::NodeID> { 10, 0, 1, 2, 3 }, *map };
        EXPECT_EQ(path->lessThanPLO(path2, solution), false);
        // path < P_LO path3
        Path path3 { std::deque<k_SPwLO::NodeID> { 2, 3, 4, 5, 13, 14 }, *map };
        EXPECT_EQ(path->lessThanPLO(path3, solution), true);

        Path prev_path { std::deque<k_SPwLO::NodeID> { 0, 1, 2, 3, 4 }, *map },
            new_path { std::deque<k_SPwLO::NodeID> { 0, 1, 11, 20 }, *map },
            solution_path { std::deque<k_SPwLO::NodeID> { 0, 10, 11, 20, 21, 30, 31, 38, 47, 56 }, *map };
        std::vector<Path> new_solution = std::vector<Path> { solution_path };
        bool zw = new_path.lessThanPLO(prev_path, new_solution);
        int zw1 = 233;
    }
}
}