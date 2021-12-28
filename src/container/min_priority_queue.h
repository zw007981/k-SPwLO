#pragma once

#include <initializer_list>
#include <stdexcept>

#include "../utils/logger/Logging.h"
#include "../utils/path.h"

namespace k_SPwLO {
// Min-priority queue Q for path.
class MinPriorityQueue {
public:
    MinPriorityQueue() = default;
    MinPriorityQueue(std::initializer_list<Path> paths)
        : q(paths)
    {
    }
    // 抛出Queue中cost最小的一条路径，如果Queue为空则抛出异常。
    Path popPath();
    // 从Queue中移除path to remove。
    void removePath(const Path& path_to_remove);
    // 将path to push加入到Queue中。
    void pushPath(const Path& path_to_push);
    // 返回Queue中存储的所有路径。
    std::set<Path> getAllPaths() const;
    // Queue中存储的元素的个数。
    size_t size() const { return this->q.size(); };
    // 判断此Queue是否为空。
    bool empty() const { return this->q.empty(); };

private:
    // Min-priority queue.
    std::set<Path> q;
};
}