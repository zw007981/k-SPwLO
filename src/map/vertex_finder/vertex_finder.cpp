#include "vertex_finder.h"

using k_SPwLO::VertexFinder;

void VertexFinder::addNode(NodeID node_id, const Position& node_pos)
{
    RangeTreePoint range_tree_point({ node_pos.x, node_pos.y }, node_id);
    m_map_range_tree_points.push_back(range_tree_point);
    is_range_tree_build = false;
}

void VertexFinder::buildRangeTree()
{
    if (m_map_range_tree_points.empty()) {
        is_range_tree_build = false;
        return;
    }
    m_range_tree_ptr = std::make_shared<MapRangeTree>(m_map_range_tree_points);
    is_range_tree_build = true;
}

int VertexFinder::size() const
{
    return m_map_range_tree_points.size();
}

k_SPwLO::NodeID VertexFinder::find(const Position& node_pos) const
{
    if (size() == 0) {
        return -1;
    }
    if (!is_range_tree_build) {
        throw std::runtime_error("Must build range tree first!");
    }

    std::vector<RangeTreePoint> result;
    result = m_range_tree_ptr->pointsInRange({ node_pos.x - x_eps, node_pos.y - y_eps },
        { node_pos.x + x_eps, node_pos.y + y_eps },
        { true, true },
        { true, true });

    if (result.empty())
        return -1;
    if (result.size() == 1)
        return result[0].value();

    return findNearestPoint(result, node_pos).value();
}

k_SPwLO::VertexFinder::RangeTreePoint VertexFinder::findNearestPoint(const std::vector<RangeTreePoint>& result, const Position& node)
{
    double best_dist = 1.0e10; // NOLINT
    RangeTreePoint best_point;
    for (const auto& ans : result) {
        double dist = std::abs(ans.asVector()[0] - node.x) + std::abs(ans.asVector()[1] - node.y);
        if (dist < best_dist) {
            best_point = ans;
            best_dist = dist;
        }
    }
    return best_point;
}
