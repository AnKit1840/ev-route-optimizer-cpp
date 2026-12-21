#pragma once

#include "algorithms/BellmanFord.h"

namespace ev {

class Dijkstra {
public:
    static SingleSourceResult run(const std::vector<std::vector<Edge>>& adjacency, std::size_t source);
};

}  // namespace ev
