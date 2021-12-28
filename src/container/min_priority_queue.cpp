#include "min_priority_queue.h"

using k_SPwLO::MinPriorityQueue;
using k_SPwLO::Path;

Path MinPriorityQueue::popPath()
{
    if (q.empty()) {
        LOG(logging::error) << "Try to pop an empty queue!!!";
        throw std::runtime_error("Try to pop an empty queue!!!");
    } else {
        Path path_to_pop = *q.begin();
        q.erase(path_to_pop);
        return path_to_pop;
    }
}

void MinPriorityQueue::removePath(const Path& path_to_remove)
{
    q.erase(path_to_remove);
}

void MinPriorityQueue::pushPath(const Path& path_to_push)
{
    q.insert(path_to_push);
}

std::set<Path> MinPriorityQueue::getAllPaths() const
{
    return q;
}