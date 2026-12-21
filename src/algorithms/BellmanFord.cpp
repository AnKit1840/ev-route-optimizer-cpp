#include "algorithms/BellmanFord.h"

#include "ev/Numeric.h"

using namespace std;

namespace ev {
namespace {

SingleSourceResult solve(const Graph& graph, Optional<size_t> source) {
    // When no source is given, initialize every vertex to 0.0 (equivalent to a
    // virtual super-source with zero-weight edges to all vertices for Johnson's potentials).
    SingleSourceResult result{
        vector<double>(graph.size(), source ? infinity : 0.0),
        vector<Optional<size_t>>(graph.size())
    };
    if (source) {
        result.distances.at(*source) = 0;
    }

    for (size_t pass = 0; pass < graph.size(); ++pass) {
        bool changed = false;
        for (const auto& edge : graph.edges()) {
            if (!isfinite(result.distances[edge.from])) {
                continue;
            }
            const double candidate = checked(result.distances[edge.from] + edge.weight);
            if (improves(candidate, result.distances[edge.to])) {
                if (pass + 1 == graph.size()) {
                    throw domain_error("Negative energy cycle detected");
                }
                result.distances[edge.to] = candidate;
                result.predecessors[edge.to] = edge.from;
                changed = true;
            }
        }
        if (!changed) {
            break;
        }
    }

    return result;
}

}  // namespace

SingleSourceResult BellmanFord::run(const Graph& graph, size_t source) {
    if (source >= graph.size()) {
        throw out_of_range("Invalid source index");
    }
    return solve(graph, source);
}

SingleSourceResult BellmanFord::potentials(const Graph& graph) {
    return solve(graph, nullopt);
}

}  // namespace ev
