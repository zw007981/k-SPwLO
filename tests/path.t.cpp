#include <gmock/gmock.h>

#include "../src/utils/path.h"

namespace testing {
namespace test_path {
    using k_SPwLO::Map;
    using k_SPwLO::Path;
    using T = std::vector<k_SPwLO::NodeID>;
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
        EXPECT_EQ((path->nodes == std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4 }), true);
        EXPECT_EQ(path->edge_to_weight.size(), 3);
        for (const auto& [edge, weight] : path->edge_to_weight) {
            EXPECT_NEAR(weight, 1.0, 0.001);
        }
        EXPECT_EQ(path->end(), 4);
        EXPECT_EQ(path->containsEdge(std::make_pair(1,2)), true);
        EXPECT_EQ(path->containsEdge(std::make_pair(2,3)), true);
        EXPECT_EQ(path->containsEdge(std::make_pair(3,4)), true);
        Path empty_path;
        EXPECT_EQ(empty_path.size(), 0);
        EXPECT_EQ(empty_path.empty(), true);
        EXPECT_NEAR(empty_path.getCost(), 0.0, 0.001);
        EXPECT_EQ((empty_path.nodes == std::deque<k_SPwLO::NodeID> {}), true);
        EXPECT_EQ(empty_path.edge_to_weight.size(), 0);
        EXPECT_EQ(empty_path.end(), -1);
    }

    TEST_F(TestPathFixture, testInitializePathUsingAnotherPath)
    {
        Path new_path { *path };
        EXPECT_EQ(new_path.size(), 4);
        EXPECT_NEAR(new_path.getCost(), 3.0, 0.001);
        EXPECT_EQ((new_path.nodes == std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4 }), true);
        EXPECT_EQ(new_path.edge_to_weight.size(), 3);
        for (const auto& [edge, weight] : new_path.edge_to_weight) {
            EXPECT_NEAR(weight, 1.0, 0.001);
        }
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

    TEST_F(TestPathFixture, testEmplaceBack)
    {
        std::optional<Path> new_path = path->emplaceBackToGenerateNewPath(5, *map);
        EXPECT_EQ((new_path.value().nodes == std::deque<k_SPwLO::NodeID> { 1, 2, 3, 4, 5 }), true);
        EXPECT_NEAR(new_path.value().cost, 4.0, 0.001);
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
        EXPECT_NEAR(new_path.value().cost, 0.0, 0.001);
        empty_path.emplaceBack(1, *map);
        EXPECT_EQ(empty_path.nodes, std::deque<k_SPwLO::NodeID> { 1 });
        EXPECT_EQ(empty_path.edge_to_weight.empty(), true);
        EXPECT_NEAR(empty_path.cost, 0.0, 0.001);
    }

    TEST_F(TestPathFixture, testOperators)
    {
        Path new_path(*path);
        EXPECT_EQ(new_path == *path, true);
        path->emplaceBack(5, *map);
        EXPECT_EQ(new_path < *path, true);
    }
}
}