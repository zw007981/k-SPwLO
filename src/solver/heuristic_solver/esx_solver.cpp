#include "esx_solver.h"

namespace k_spwlo {
// 每条结果只在被接受时对当前通行图评分一次。
ESXSolver::EdgeHeap ESXSolver::BuildEdges(const Path& path, const EdgeFilter& graph,
                                          SearchStats& stats, PointSearch& workspace) {
    std::vector<EdgeWithPrio> edges;
    edges.reserve(path.size() - 1);
    for (size_t index = 1; index < path.size(); ++index) {
        edges.emplace_back(EdgeID{path.nodes_[index - 1], path.nodes_[index]}, graph, workspace);
        stats.local_searches += edges.back().searches_;
    }
    stats.edge_pushes += edges.size();
    return buildMaxDHeap<EdgeWithPrio>(2, std::move(edges));
}

bool ESXSolver::ComputeOverlaps(const Path& candidate, const Solution& accepted, double theta,
                                std::vector<double>& ratios, SearchStats& stats) {
    ratios.clear();
    bool valid = true;
    for (const auto& path : accepted) {
        ++stats.overlap_scans;
        const auto shared = candidate.sharedWeight(path);
        const auto passed = WithinLimit(shared, path.getCost(), theta);
        ratios.emplace_back(passed ? -1 : shared / path.getCost());
        valid = valid && passed;
    }
    return valid;
}

// 在仍违规且有可试边的结果中选择最大重叠比，并列保留先入者。
std::optional<EdgeID> ESXSolver::SelectEdge(const std::vector<double>& ratios,
                                            std::vector<EdgeHeap>& heaps, const EdgeFilter& graph,
                                            const ProtectedEdges& bridges, SearchStats& stats) {
    std::optional<size_t> selected;
    double largest = -1;
    for (size_t index = 0; index < heaps.size(); ++index) {
        auto& heap = heaps[index];
        while (!heap.empty()) {
            const auto edge = heap.top().edge_;
            if (!bridges.count(edge) && !graph.isEdgeRemoved(edge.first, edge.second)) {
                break;
            }
            heap.pop();
            ++stats.edge_pops;
        }
        if (heap.empty()) {
            continue;
        }
        if (ratios[index] > largest) {
            selected = index;
            largest = ratios[index];
        }
    }
    if (!selected) {
        return std::nullopt;
    }
    ++stats.edge_pops;
    return heaps[*selected].popAndReturn().edge_;
}

Solution ESXSolver::findKShortestPaths(const Query& query) {
    auto result = initial(query);
    if (result.empty() || query.k == 1 || query.src_node == query.tgt_node) {
        return result;
    }
    EdgeFilter graph(map_);
    PointSearch workspace(graph);
    ProtectedEdges bridges;
    std::vector<double> ratios;
    ratios.reserve(result.capacity());
    std::vector<EdgeHeap> heaps;
    heaps.reserve(result.capacity());
    stats_.attempts.reserve(result.front().size());
    while (result.size() < static_cast<size_t>(query.k)) {
        heaps.emplace_back(BuildEdges(result.back(), graph, stats_, workspace));
        ComputeOverlaps(result.back(), result, query.theta, ratios, stats_);
        stats_.workspace_searches = workspace.searches();
        stats_.reset_nodes = workspace.resetNodes();
        while (true) {
            const auto edge = SelectEdge(ratios, heaps, graph, bridges, stats_);
            if (!edge) {
                return result;
            }
            const auto [from, to] = *edge;
            stats_.attempts.emplace_back(*edge);
            graph.removeEdge(from, to);
            ++stats_.global_searches;
            auto nodes = workspace.findPath(query.src_node, query.tgt_node);
            stats_.workspace_searches = workspace.searches();
            stats_.reset_nodes = workspace.resetNodes();
            if (nodes.empty()) {
                // 后续只会删边，无法恢复有限距离的边不必重试。
                graph.recoverEdge(from, to);
                bridges.emplace(*edge);
                ++stats_.restored;
                continue;
            }
            Path candidate(nodes, graph);
            ++stats_.candidates;
            // 即便最后一个堆已空也复核全部结果，成功禁边跨轮保留。
            if (ComputeOverlaps(candidate, result, query.theta, ratios, stats_)) {
                result.emplace_back(std::move(candidate));
                break;
            }
            ++stats_.overlap;
        }
    }
    return result;
}
}
