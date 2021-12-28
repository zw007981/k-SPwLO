#include <gmock/gmock.h>

#include "../src/container/min_priority_queue.h"

namespace testing {
namespace test_min_priority_queue {
    using k_SPwLO::Map;
    using k_SPwLO::MinPriorityQueue;
    using k_SPwLO::Path;
    class TestMinPriorityQueueFixture : public Test {
    public:
        void SetUp() override
        {
            std::string map_file_path = "../data/map_example.txt";
            map = new Map(map_file_path);
            path1 = Path(std::deque<k_SPwLO::NodeID> { 0 }, *map);
            path2 = Path(std::deque<k_SPwLO::NodeID> { 0, 1 }, *map);
            path3 = Path(std::deque<k_SPwLO::NodeID> { 0, 10, 19 }, *map);
            path4 = Path(std::deque<k_SPwLO::NodeID> { 0, 10, 11, 20 }, *map);
            queue = new MinPriorityQueue { path1, path2, path3 };
        }
        void TearDown() override
        {
            delete queue;
            delete map;
        }
        Map* map;
        MinPriorityQueue* queue;
        Path path1, path2, path3, path4;
    };

    TEST_F(TestMinPriorityQueueFixture, testInitializeQueue)
    {
        EXPECT_EQ(queue->size(), 3);
        EXPECT_EQ(queue->empty(), false);
        EXPECT_EQ(queue->getAllPaths().size(), 3);
        EXPECT_EQ(queue->getAllPaths().count(path1), 1);
        EXPECT_EQ(queue->getAllPaths().count(path2), 1);
        EXPECT_EQ(queue->getAllPaths().count(path3), 1);
    }

    TEST_F(TestMinPriorityQueueFixture, testPopPath)
    {
        Path path_with_min_cost = queue->popPath();
        EXPECT_NEAR(path_with_min_cost.getCost(), 0.0, 0.001);
        EXPECT_EQ(queue->size(), 2);
        EXPECT_EQ(queue->getAllPaths().count(path_with_min_cost), 0);
    }

    TEST_F(TestMinPriorityQueueFixture, testRemovePath)
    {
        queue->removePath(path4);
        EXPECT_EQ(queue->size(), 3);
        queue->removePath(path2);
        EXPECT_EQ(queue->size(), 2);
        EXPECT_EQ(queue->getAllPaths().count(path2), 0);
    }

    TEST_F(TestMinPriorityQueueFixture, testPushPath)
    {
        queue->pushPath(path2);
        EXPECT_EQ(queue->size(), 3);
        EXPECT_EQ(queue->getAllPaths().count(path4), 0);
        queue->pushPath(path4);
        EXPECT_EQ(queue->size(), 4);
        EXPECT_EQ(queue->getAllPaths().count(path4), 1);
        Path path2_ = Path(std::deque<k_SPwLO::NodeID> { 0, 10 }, *map);
        queue->pushPath(path2_);
        EXPECT_EQ(queue->size(), 5);
    }
}
}