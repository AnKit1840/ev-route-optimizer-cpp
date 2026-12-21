#pragma once

#include "algorithms/Johnson.h"

namespace ev {

struct Route {
    std::vector<std::size_t> stations;
    double energy;

    bool reachable() const { return !stations.empty(); }
};

class RouteOptimizer {
public:
    explicit RouteOptimizer(Graph graph);

    Route route(const std::string& source, const std::string& target) const;
    std::vector<Route> from(const std::string& source) const;

    const Graph& graph() const { return graph_; }
    const AllPairsResult& allPairs() const { return result_; }

private:
    Graph graph_;
    AllPairsResult result_;
};

}  // namespace ev
