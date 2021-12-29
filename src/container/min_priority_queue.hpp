#pragma once

#include <initializer_list>
#include <set>
#include <stdexcept>

#include "../utils/logger/Logging.h"

namespace k_SPwLO {
// Min-priority queue Q (对于路径和节点均适用)。
template <typename T>
class MinPriorityQueue {
public:
    MinPriorityQueue() = default;
    MinPriorityQueue(std::initializer_list<T> elements)
        : queue(elements)
    {
    }
    // 抛出queue中cost最小的一个元素，如果queue为空则抛出异常。
    T pop()
    {
        if (queue.empty()) {
            LOG(logging::error) << "Try to pop an empty queue!!!";
            throw std::runtime_error("Try to pop an empty queue!!!");
        } else {
            T element_to_pop = *queue.begin();
            queue.erase(element_to_pop);
            return element_to_pop;
        }
    }
    // 从queue中移除element to remove。
    void remove(const T& element_to_remove)
    {
        queue.erase(element_to_remove);
    }
    // 将element to push加入到queue中。
    void push(const T& element_to_push)
    {
        queue.insert(element_to_push);
    }
    // 返回queue中存储的所有元素。
    std::set<T> getAllElementsSotred() const
    {
        return queue;
    }
    // Queue中存储的元素的个数。
    size_t size() const { return queue.size(); }
    // 判断此queue是否为空。
    bool empty() const { return queue.empty(); }
    // 清空此queue。
    void clear() { queue.clear(); }

private:
    // 此queue中存储的元素。
    std::set<T> queue;
};
}