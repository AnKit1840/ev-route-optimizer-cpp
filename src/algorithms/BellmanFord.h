#pragma once

#include "ev/Optional.h"
#include "graph/Graph.h"

namespace ev {

struct SingleSourceResult {
    std::vector<double> distances;
    std::vector<Optional<std::size_t>> predecessors;
};

class BellmanFord {
public:
    static SingleSourceResult run(const Graph& graph, std::size_t source);
    static SingleSourceResult potentials(const Graph& graph);
};

}  // namespace ev
