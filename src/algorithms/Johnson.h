#pragma once

#include "algorithms/BellmanFord.h"

namespace ev {

struct AllPairsResult {
    std::vector<std::vector<double>> distances;
    std::vector<std::vector<Optional<std::size_t>>> predecessors;
};

class Johnson {
public:
    static AllPairsResult run(const Graph& graph);
};

}  // namespace ev
