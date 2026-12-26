#include "../src/container/heap.hpp"

#include <gtest/gtest.h>

#include <random>
#include <set>

#include "../src/container/priority_queue.hpp"
#include "../src/util/node_with_cost.h"
#include "heap_probe.hpp"

namespace k_spwlo::test_heap {
// 空堆拒绝读取，任意分叉数都应按有序参考弹出。
TEST(Heap, Ordered) {
    std::mt19937 engine(0);
    std::vector<int> values;
    values.reserve(100);
    for (int index = 0; index < 100; ++index) {
        values.emplace_back(engine() % 30);
    }
    for (int degree : {2, 3, 8}) {
        auto heap = buildMinDHeap<int>(degree, values);
        for (int value : std::multiset<int>(values.begin(), values.end())) {
            EXPECT_EQ(heap.popAndReturn(), value);
        }
        EXPECT_THROW(heap.top(), std::out_of_range);
        heap.push(7);
        EXPECT_EQ(heap.popAndReturn(), 7);
    }
    EXPECT_THROW(createEmptyMinDHeap<int>(1), std::invalid_argument);
}

// 大小堆改善键都要上浮，弹出后索引必须可复用。
TEST(PriorityQueue, Update) {
    const std::vector<int> nodes{0, 1, 2};
    const std::vector<int> keys{5, 3, 1};
    auto maximum = buildMaxPriQueue<int, int>(3, nodes, keys);
    maximum.updatePriority(2, 9);
    EXPECT_EQ(maximum.popAndReturn().first, 2);
    EXPECT_FALSE(maximum.contains(2));
    auto minimum = buildMinPriQueue<int, int>(3, nodes, keys);
    minimum.updatePriority(0, 0);
    EXPECT_EQ(minimum.popAndReturn().first, 0);
    minimum.push(0, 8);
    EXPECT_EQ(minimum.getPriority(0), 8);
    EXPECT_THROW(minimum.push(0, 1), std::logic_error);
    EXPECT_THROW(minimum.updatePriority(0, 9), std::logic_error);
    EXPECT_THROW(minimum.updatePriority(-1, 0), std::out_of_range);
}

// 交替更新和重新插入，逐次对照有序集合以发现错位索引。
TEST(PriorityQueue, Reference) {
    std::mt19937 engine(12);
    auto queue = createEmptyMaxPriQueue<int, int>(4);
    queue.reserve(15);
    std::set<std::pair<int, int>> reference;
    for (int step = 1; step <= 300; ++step) {
        int node = engine() % 15;
        if (queue.contains(node)) {
            reference.erase({queue.getPriority(node), node});
            queue.updatePriority(node, step);
        } else {
            queue.push(node, step);
        }
        reference.emplace(step, node);
        if (step % 3 == 0) {
            EXPECT_EQ(queue.popAndReturn().first, reference.rbegin()->second);
            reference.erase(std::prev(reference.end()));
        }
        for (auto [key, element] : reference) {
            EXPECT_EQ(queue.getPriority(element), key);
        }
    }
}

// 代价极为接近时仍以真实代价为第一排序键。
TEST(Heap, StrictOrder) {
    const NodeWithCost first(3, 1), second(2, 1.0006), third(1, 1.0012);
    EXPECT_TRUE(third > second && second > first && third > first);
}

// 插入复制失败后，实际大小和反查表都应保持不变。
TEST(HeapSafety, FailedConstruction) {
    auto heap = createEmptyMinDHeap<HeapProbe>();
    auto queue = createEmptyMinPriQueue<int, HeapProbe>();
    const HeapProbe item(3);
    HeapProbe::FAIL_COPY = true;
    EXPECT_THROW(heap.push(item), std::runtime_error);
    EXPECT_THROW(queue.push(1, item), std::runtime_error);
    HeapProbe::FAIL_COPY = false;
    ASSERT_TRUE(heap.empty());
    ASSERT_FALSE(queue.contains(1));
    heap.push(item);
    queue.push(1, item);
    EXPECT_EQ(heap.popAndReturn().value, 3);
    EXPECT_EQ(queue.getPriority(1).value, 3);
}

// 右值建堆、移动堆和移除头元素都不应复制剩余元素。
TEST(HeapSafety, MoveStorage) {
    auto heap = createEmptyMinDHeap<HeapProbe>();
    auto queue = createEmptyMinPriQueue<int, HeapProbe>();
    queue.reserve(4);
    for (int key : {3, 2, 1, 0}) {
        heap.push(HeapProbe(key));
        queue.push(key, HeapProbe(key));
    }
    HeapProbe::COPIES = 0;
    auto other = std::move(heap);
    auto indexed = std::move(queue);
    EXPECT_TRUE(heap.empty());
    EXPECT_TRUE(queue.empty());
    EXPECT_EQ(other.popAndReturn().value, 0);
    EXPECT_EQ(indexed.popAndReturn().first, 0);
    indexed.pop();
    EXPECT_EQ(indexed.getPriority(2).value, 2);
    EXPECT_EQ(HeapProbe::COPIES, 0);
}

// 上浮比较失败时保留原有堆与键，随后可再次插入。
TEST(HeapSafety, ThrowingComparison) {
    auto heap = createEmptyMinDHeap<HeapProbe>();
    auto queue = createEmptyMinPriQueue<int, HeapProbe>();
    heap.push(HeapProbe(3));
    queue.push(3, HeapProbe(3));
    HeapProbe::FAIL_COMPARE = true;
    EXPECT_THROW(heap.push(HeapProbe(1)), std::runtime_error);
    EXPECT_THROW(queue.push(1, HeapProbe(1)), std::runtime_error);
    HeapProbe::FAIL_COMPARE = false;
    ASSERT_EQ(heap.size(), 1U);
    ASSERT_EQ(queue.size(), 1U);
    EXPECT_FALSE(queue.contains(1));
    EXPECT_EQ(queue.top(), 3);
    heap.push(HeapProbe(1));
    queue.push(1, HeapProbe(1));
    EXPECT_EQ(heap.top().value, 1);
    EXPECT_EQ(queue.top(), 1);
    EXPECT_THROW(queue.getPriority(42), std::out_of_range);
}

// 索引插入和 contains 调用的哈希异常都必须可捕获。
TEST(HeapSafety, HashFailure) {
    auto queue = createEmptyMinPriQueue<int, int, ThrowingHash>();
    queue.push(1, 5);
    ThrowingHash::REJECTED = 2;
    EXPECT_THROW(queue.push(2, 3), std::runtime_error);
    EXPECT_THROW(queue.contains(2), std::runtime_error);
    ThrowingHash::REJECTED = -1;
    ASSERT_EQ(queue.size(), 1U);
    EXPECT_EQ(queue.getPriority(1), 5);
    EXPECT_FALSE(queue.contains(2));
    queue.push(2, 3);
    EXPECT_EQ(queue.popAndReturn().first, 2);
}

// 出队重排时抛错，堆和索引均应清空，调用者可以重用。
TEST(HeapSafety, FailedSiftDown) {
    auto heap = createEmptyMinDHeap<HeapProbe>();
    auto queue = createEmptyMinPriQueue<int, HeapProbe>();
    queue.reserve(3);
    for (int key : {1, 2, 3}) {
        heap.push(HeapProbe(key));
        queue.push(key, HeapProbe(key));
    }
    HeapProbe::FAIL_COMPARE = true;
    EXPECT_THROW(heap.pop(), std::runtime_error);
    EXPECT_THROW(queue.popAndReturn(), std::runtime_error);
    HeapProbe::FAIL_COMPARE = false;
    EXPECT_TRUE(heap.empty());
    EXPECT_TRUE(queue.empty());
    EXPECT_FALSE(queue.contains(2));
    heap.push(HeapProbe(2));
    queue.push(2, HeapProbe(2));
    EXPECT_EQ(heap.top().value, queue.top());
}

// 覆盖可复用旧存储和必须扩容两种情形，失败后仍按原最大堆排序。
TEST(HeapSafety, HeapCopyAssignment) {
    auto source = createEmptyMinDHeap<HeapProbe>(3);
    for (int key = 2; key <= 10; ++key) {
        source.push(HeapProbe(key));
    }
    for (const size_t capacity : {2U, 16U}) {
        SCOPED_TRACE(capacity);
        std::vector<HeapProbe> nodes;
        nodes.reserve(capacity);
        nodes.emplace_back(1);
        nodes.emplace_back(9);
        auto target = buildMaxDHeap<HeapProbe>(2, std::move(nodes));
        HeapProbe::FAIL_COPY = true;
        EXPECT_THROW(target = source, std::runtime_error);
        HeapProbe::FAIL_COPY = false;
        ASSERT_EQ(target.size(), 2U);
        ASSERT_EQ(target.top().value, 9);
        target.push(HeapProbe(5));
        for (int key : {9, 5, 1}) {
            EXPECT_EQ(target.popAndReturn().value, key);
        }
        target = source;
        for (int key = 2; key <= 10; ++key) {
            EXPECT_EQ(target.popAndReturn().value, key);
        }
        EXPECT_EQ(source.size(), 9U);
    }
}

// 失败不得把源元素写入旧索引覆盖的位置，复用和扩容都应可恢复。
TEST(HeapSafety, QueueCopyAssignment) {
    auto source = createEmptyMinPriQueue<int, HeapProbe>(3);
    source.reserve(2);
    source.push(1, HeapProbe(10));
    source.push(2, HeapProbe(20));
    for (const size_t capacity : {1U, 4U}) {
        SCOPED_TRACE(capacity);
        auto target = createEmptyMaxPriQueue<int, HeapProbe>();
        target.reserve(capacity);
        target.push(9, HeapProbe(90));
        HeapProbe::FAIL_COPY = true;
        EXPECT_THROW(target = source, std::runtime_error);
        HeapProbe::FAIL_COPY = false;
        ASSERT_EQ(target.size(), 1U);
        EXPECT_FALSE(target.contains(1));
        EXPECT_FALSE(target.contains(2));
        ASSERT_TRUE(target.contains(9));
        EXPECT_EQ(target.getPriority(9).value, 90);
        // 反查表与堆顶不一致时，禁止对损坏的队列继续弹出。
        ASSERT_EQ(target.top(), 9);
        target.push(5, HeapProbe(50));
        EXPECT_EQ(target.top(), 9);
        EXPECT_EQ(target.popAndReturn().first, 9);
        EXPECT_EQ(target.popAndReturn().first, 5);
        target = source;
        EXPECT_EQ(target.getPriority(2).value, 20);
        EXPECT_EQ(target.popAndReturn().first, 1);
        EXPECT_EQ(target.popAndReturn().first, 2);
        EXPECT_EQ(source.top(), 1);
    }
}

// 移走比较器和存储后，通过重新赋值复用源容器，不能复制元素。
TEST(HeapSafety, ReassignAfterMove) {
    auto heap = createEmptyMinDHeap<HeapProbe>();
    auto queue = createEmptyMinPriQueue<int, HeapProbe>();
    heap.push(HeapProbe(3));
    queue.push(3, HeapProbe(3));
    HeapProbe::COPIES = 0;
    auto moved_heap = std::move(heap);
    auto moved_queue = std::move(queue);
    heap = createEmptyMaxDHeap<HeapProbe>();
    queue = createEmptyMaxPriQueue<int, HeapProbe>();
    queue.reserve(2);
    for (int key : {1, 2}) {
        heap.push(HeapProbe(key));
        queue.push(key, HeapProbe(key));
    }
    EXPECT_EQ(heap.top().value, 2);
    EXPECT_EQ(queue.top(), 2);
    heap = std::move(moved_heap);
    queue = std::move(moved_queue);
    EXPECT_EQ(heap.top().value, 3);
    EXPECT_EQ(queue.getPriority(3).value, 3);
    EXPECT_EQ(HeapProbe::COPIES, 0);
}
}
