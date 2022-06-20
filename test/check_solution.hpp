#pragma once

#include <float.h>
#include <iomanip>

#include "../src/map/map_interface.h"
#include "../src/solver/a_star_solver.h"
#include "../src/solver/base_solver.h"
#include "../src/util/constants.h"
#include "../src/util/logger/easylogging++.h"
#include "../src/util/path.h"

namespace k_SPwLO {
class CheckSolution {
public:
    // 检查sol是否合法：1)起始/目标点与query相同；2）路径中的边在地图中存在；
    // 3）路径之间相似度小于theta；4）最短路径的长度与最优路径的相等。
    static bool isSolutionValid(const Query& query, const Solution& sol, const MapInterface& map)
    {
        auto optimal_path = Path { AStarSolver::findPath(query.src_node, query.tgt_node, map), map };
        // =================================================================若A*求解器无解则不应该找到任何路径。
        if (optimal_path.empty() && !sol.empty()) {
            LOG(ERROR) << "In this case, no path should be found!!!";
            return false;
        }
        double smallest_cost = DBL_MAX;
        for (int i = 0; i < sol.size(); ++i) {
            const auto& lhs = sol[i];
            smallest_cost = std::min(lhs.getCost(), smallest_cost);
            // =================================================================路径不能为空。
            if (lhs.empty()) {
                LOG(ERROR) << "Path is empty!!!";
                return false;
            }
            // =================================================================起始/目标点与query相同。
            if (lhs.nodes_.front() != query.src_node || lhs.nodes_.back() != query.tgt_node) {
                LOG(ERROR) << lhs.getInfoOfPath(map) << " does not match query: " << query.getInfoInStr(map) << "!!!";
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
                // =================================================================相似度必须小于theta。
                double overlap = 0.0;
                for (const auto& edge : lhs_edges) {
                    if (rhs.containsEdge(edge)) {
                        overlap += map.getEdgeCost(edge.first, edge.second);
                    }
                }
                double similarity = overlap / std::max(std::min(lhs.getCost(), rhs.getCost()), DOUBLE_EPS);
                if (similarity >= query.theta + DOUBLE_EPS) {
                    LOG(ERROR) << "Similarity between " << rhs.getInfoOfPath(map) << " and " << lhs.getInfoOfPath(map)
                               << std::setprecision(3) << " is " << similarity << " exceeds " << query.theta << "!!!";
                    return false;
                }
            }
        }
        // =================================================================最短路径的长度与最优路径的相等。
        if (smallest_cost > optimal_path.getCost() - 0.001) {
            LOG(ERROR) << "Smallest cost of paths in solution exceeds " << optimal_path.getCost() << "!!!";
            return false;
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