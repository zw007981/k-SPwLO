#include <gmock/gmock.h>

#include "../src/container/min_priority_queue.hpp"
#include "../src/utils/node_with_cost.h"

namespace testing {
namespace test_min_priority_queue_for_node {
    using k_SPwLO::MinPriorityQueue;
    using k_SPwLO::NodeID;
    using k_SPwLO::NodeWithCost;
    class TestMinPriQForNodeFixture : public Test {
    public:
        void SetUp() override
        {
            node1 = NodeWithCost(1, 1.0);
            node2 = NodeWithCost(2, 2.0);
            node3 = NodeWithCost(3, 1.0);
            node4 = NodeWithCost(1, 2.0);
            queue = new MinPriorityQueue<NodeWithCost> { node1, node2 };
        }
        void TearDown() override
        {
            delete queue;
        }
        MinPriorityQueue<NodeWithCost>* queue;
        NodeWithCost node1, node2, node3, node4;
    };

    TEST_F(TestMinPriQForNodeFixture, testQueueInitialization)
    {
        auto all_nodes = queue->getAllElementsSotred();
        EXPECT_EQ(all_nodes.size(), 2);
        EXPECT_EQ(all_nodes.count(node1), 1);
        EXPECT_EQ(all_nodes.count(node2), 1);
    }

    TEST_F(TestMinPriQForNodeFixture, testPop)
    {
        NodeWithCost node0 { 0, 0.0 };
        queue->push(node0);
        auto element1 = queue->pop();
        EXPECT_EQ(element1.node_id, 0);
        EXPECT_NEAR(element1.cost, 0.0, 0.001);
        auto element2 = queue->pop();
        EXPECT_EQ(element2.node_id, 1);
        EXPECT_NEAR(element2.cost, 1.0, 0.001);
        auto element3 = queue->pop();
        EXPECT_THROW(queue->pop(), std::runtime_error);
    }

    TEST_F(TestMinPriQForNodeFixture, testRemove)
    {
        queue->remove(node3);
        EXPECT_EQ(queue->size(), 2);
        queue->remove(node2);
        EXPECT_EQ(queue->size(), 1);
    }

    TEST_F(TestMinPriQForNodeFixture, testPush)
    {
        queue->push(node3);
        EXPECT_EQ(queue->size(), 3);
        queue->push(node4);
        EXPECT_EQ(queue->size(), 4);
        NodeWithCost node1_ { node1 };
        queue->push(node1_);
        EXPECT_EQ(queue->size(), 4);
    }

    TEST_F(TestMinPriQForNodeFixture, testClear)
    {
        EXPECT_EQ(queue->empty(), false);
        queue->clear();
        EXPECT_EQ(queue->empty(), true);
    }
}
}