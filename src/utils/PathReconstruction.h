#pragma once

#include "algorithms/BellmanFord.h"

namespace ev {

std::vector<std::size_t> reconstructPath(
    std::size_t source,
    std::size_t target,
    const std::vector<double>& distances,
    const std::vector<Optional<std::size_t>>& predecessors);

}  // namespace ev
