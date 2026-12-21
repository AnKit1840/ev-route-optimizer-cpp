#include "algorithms/Dijkstra.h"

#include "ev/Numeric.h"

#include <functional>
#include <queue>

using namespace std;

namespace ev {

SingleSourceResult Dijkstra::run(const vector<vector<Edge>>& adjacency, size_t source) {
    if (source >= adjacency.size()) {
        throw out_of_range("Invalid source index");
    }

    for (size_t u = 0; u < adjacency.size(); ++u) {
        for (const auto& edge : adjacency[u]) {
            if (edge.from != u || edge.to >= adjacency.size() || !isfinite(edge.weight) || edge.weight < 0) {
                throw invalid_argument("Dijkstra requires valid nonnegative edges");
            }
        }
    }

    SingleSourceResult result{
        vector<double>(adjacency.size(), infinity),
        vector<Optional<size_t>>(adjacency.size())
    };

    using Entry = pair<double, size_t>;
    priority_queue<Entry, vector<Entry>, greater<Entry>> queue;

    result.distances[source] = 0;
    queue.emplace(0, source);

    while (!queue.empty()) {
        const auto top = queue.top();
        queue.pop();

        const double distance = top.first;
        const size_t u = top.second;
        if (distance > result.distances[u]) {
            continue;  // Skip stale queue entries (lazy deletion).
        }

        for (const auto& edge : adjacency[u]) {
            const double candidate = checked(distance + edge.weight);
            if (improves(candidate, result.distances[edge.to])) {
                result.distances[edge.to] = candidate;
                result.predecessors[edge.to] = u;
                queue.emplace(candidate, edge.to);
            }
        }
    }

    return result;
}

}  // namespace ev
