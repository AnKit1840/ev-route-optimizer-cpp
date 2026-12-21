#include "algorithms/Johnson.h"

#include "algorithms/Dijkstra.h"
#include "ev/Numeric.h"

#include <algorithm>

using namespace std;

namespace ev {

AllPairsResult Johnson::run(const Graph& graph) {
    const auto h = BellmanFord::potentials(graph).distances;
    auto adjacency = graph.adjacency();

    for (auto& outgoing : adjacency) {
        for (auto& edge : outgoing) {
            const double weight = checked(checked(edge.weight + h[edge.from]) - h[edge.to]);
            if (weight < -epsilon) {
                throw domain_error("Reweighting produced a negative edge beyond tolerance");
            }
            edge.weight = max(0.0, weight);  // Clamp tiny negative floating-point residuals.
        }
    }

    AllPairsResult result;
    for (size_t source = 0; source < graph.size(); ++source) {
        auto row = Dijkstra::run(adjacency, source);
        for (size_t target = 0; target < graph.size(); ++target) {
            if (isfinite(row.distances[target])) {
                row.distances[target] = checked(checked(row.distances[target] - h[source]) + h[target]);
            }
        }
        result.distances.push_back(move(row.distances));
        result.predecessors.push_back(move(row.predecessors));
    }

    return result;
}

}  // namespace ev
