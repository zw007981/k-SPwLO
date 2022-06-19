#pragma once

#include <iomanip>

#include "../src/map/map_interface.h"
#include "../src/solver/base_solver.h"
#include "../src/util/constants.h"
#include "../src/util/logger/easylogging++.h"
#include "../src/util/path.h"

namespace k_SPwLO {
class CheckSolution {
public:
    // 检查sol是否合法：1)路径之间相似度小于theta；2）路径中的边在地图中存在；3）起始/终止点完全相同。
    static bool isSolutionValid(const Solution& sol, const MapInterface& map, double theta)
    {
        for (int i = 0; i < sol.size(); ++i) {
            const auto& lhs = sol[i];
            // =================================================================路径不能为空。
            if (lhs.empty()) {
                LOG(ERROR) << "Path is empty!!!";
                return false;
            }
            // =================================================================每条边都必须合法。
            const auto lhs_edges = CheckSolution::getEdgesOfPath(lhs);
            for (const auto& edge : lhs_edges) {
                if (!map.isEdgeExist(edge.first, edge.second)) {
                    LOG(ERROR) << "Edge of path " << lhs.getInfoOfPath(map) << ": " << map.getNodeInfo(edge.first)
                               << "-->" << map.getNodeInfo(edge.second) << " does not exist!!!";
                    return false;
                }
            }
            for (int j = i + 1; j < sol.size(); ++j) {
                const auto& rhs = sol[j];
                // =================================================================两条路径的起始点必须相同。
                if (lhs.nodes_.front() != rhs.nodes_.front() || lhs.nodes_.back() != rhs.nodes_.back()) {
                    LOG(ERROR) << lhs.getInfoOfPath(map) << " does not match " << rhs.getInfoOfPath(map) << "!!!";
                    return false;
                }
                // =================================================================相似度必须小于theta。
                double overlap = 0.0;
                for (const auto& edge : lhs_edges) {
                    if (rhs.containsEdge(edge)) {
                        overlap += map.getEdgeCost(edge.first, edge.second);
                    }
                }
                double similarity = overlap / std::max(std::min(lhs.getCost(), rhs.getCost()), DOUBLE_EPS);
                if (similarity >= theta + DOUBLE_EPS) {
                    LOG(ERROR) << "Similarity between " << rhs.getInfoOfPath(map) << " and " << lhs.getInfoOfPath(map)
                               << std::setprecision(3) << " is " << similarity << " exceeds " << theta << "!!!";
                    return false;
                }
            }
        }
        return true;
    }

protected:
    // 按顺序读取path中的边。
    static std::vector<EdgeID> getEdgesOfPath(const Path& path)
    {
        auto edges = std::vector<EdgeID>();
        if (path.size() >= 2) {
            for (int i = 0; i < path.size() - 1; ++i) {
                edges.emplace_back(std::make_pair(path.nodes_[i], path.nodes_[i + 1]));
            }
        }
    }
};
}