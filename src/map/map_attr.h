#pragma once

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/graph_traits.hpp>

namespace k_SPwLO {
using NodeID = int;
using Edge = std::pair<NodeID, NodeID>;
using Graph = boost::adjacency_list<boost::vecS, boost::vecS, boost::bidirectionalS,
    boost::no_property, boost::property<boost::edge_weight_t, double>>;
}