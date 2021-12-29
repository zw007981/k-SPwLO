#include <gmock/gmock.h>

#include <memory>

#include "../src/container/min_priority_queue.hpp"
#include "../src/utils/path.h"

namespace testing {
namespace test_min_priority_queue_for_path {
    using k_SPwLO::Map;
    using k_SPwLO::MinPriorityQueue;
    using k_SPwLO::NodeID;
    using k_SPwLO::Path;
    class TestMinPriQForPathFixture : public Test {
    public:
        void SetUp() override
        {
            std::string map_file_path = "../data/map_example.txt";
            map = std::make_shared<Map>(map_file_path);
            path1 = Path(std::deque<NodeID> { 0 }, *map);
            path2 = Path(std::deque<NodeID> { 0, 1 }, *map);
            path3 = Path(std::deque<NodeID> { 0, 10, 19 }, *map);
            path4 = Path(std::deque<NodeID> { 0, 10, 11, 20 }, *map);
            queue = new MinPriorityQueue<Path> { path1, path2, path3 };
        }
        void TearDown() override
        {
            delete queue;
        }
        std::shared_ptr<Map> map;
        MinPriorityQueue<Path>* queue;
        Path path1, path2, path3, path4;
    };

    TEST_F(TestMinPriQForPathFixture, testInitializeQueue)
    {
        EXPECT_EQ(queue->size(), 3);
        EXPECT_EQ(queue->empty(), false);
        EXPECT_EQ(queue->getAllElementsSotred().size(), 3);
        EXPECT_EQ(queue->getAllElementsSotred().count(path1), 1);
        EXPECT_EQ(queue->getAllElementsSotred().count(path2), 1);
        EXPECT_EQ(queue->getAllElementsSotred().count(path3), 1);
    }

    TEST_F(TestMinPriQForPathFixture, testPopPath)
    {
        Path path_with_min_cost = queue->pop();
        EXPECT_NEAR(path_with_min_cost.getCost(), 0.0, 0.001);
        EXPECT_EQ(queue->size(), 2);
        EXPECT_EQ(queue->getAllElementsSotred().count(path_with_min_cost), 0);
    }

    TEST_F(TestMinPriQForPathFixture, testRemovePath)
    {
        queue->remove(path4);
        EXPECT_EQ(queue->size(), 3);
        queue->remove(path2);
        EXPECT_EQ(queue->size(), 2);
        EXPECT_EQ(queue->getAllElementsSotred().count(path2), 0);
    }

    TEST_F(TestMinPriQForPathFixture, testPushPath)
    {
        queue->push(path2);
        EXPECT_EQ(queue->size(), 3);
        EXPECT_EQ(queue->getAllElementsSotred().count(path4), 0);
        queue->push(path4);
        EXPECT_EQ(queue->size(), 4);
        EXPECT_EQ(queue->getAllElementsSotred().count(path4), 1);
        Path path2_ = Path(std::deque<NodeID> { 0, 10 }, *map);
        queue->push(path2_);
        EXPECT_EQ(queue->size(), 5);
    }
}
}