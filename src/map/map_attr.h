#pragma once

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/filtered_graph.hpp>
#include <boost/graph/graph_traits.hpp>

namespace k_SPwLO {
using Graph = boost::adjacency_list<boost::vecS, boost::vecS, boost::bidirectionalS,
    boost::no_property, boost::property<boost::edge_weight_t, double>>;
using NodeDscrptr = boost::graph_traits<Graph>::vertex_descriptor;
using EdgeDscrptr = boost::graph_traits<Graph>::edge_descriptor;
using NodeID = int;
using Edge = std::pair<NodeID, NodeID>;

struct NodesRemoved {
    NodesRemoved(const boost::unordered_set<NodeDscrptr>& _nodes_removed)
        : nodes_removed(_nodes_removed)
    {
    }
    bool operator()(const NodeDscrptr& node_descriptor) const
    {
        return nodes_removed.count(node_descriptor) == 1;
    }
    const boost::unordered_set<NodeDscrptr>& nodes_removed;
};

struct EdgesRemoved {
    EdgesRemoved(const boost::unordered_set<EdgeDscrptr>& _edges_removed)
        : edges_removed(_edges_removed)
    {
    }
    bool operator()(const EdgeDscrptr& edge_descriptor) const
    {
        return edges_removed.count(edge_descriptor) == 1;
    }
    const boost::unordered_set<EdgeDscrptr>& edges_removed;
};

using FilteredGraph = boost::filtered_graph<Graph, NodesRemoved, EdgesRemoved>;
}