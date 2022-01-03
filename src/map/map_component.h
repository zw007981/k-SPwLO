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
}