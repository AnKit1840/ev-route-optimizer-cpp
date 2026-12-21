#include "utils/PathReconstruction.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

using namespace std;

namespace ev {

vector<size_t> reconstructPath(
    size_t source,
    size_t target,
    const vector<double>& distances,
    const vector<Optional<size_t>>& predecessors) {
    if (source >= distances.size() || target >= distances.size() || predecessors.size() != distances.size()) {
        throw out_of_range("Invalid path reconstruction dimensions");
    }
    if (!isfinite(distances[target])) {
        return {};
    }

    vector<size_t> path;
    for (size_t steps = 0; steps < distances.size(); ++steps) {
        path.push_back(target);
        if (target == source) {
            reverse(path.begin(), path.end());
            return path;
        }
        if (!predecessors.at(target)) {
            throw logic_error("Missing path predecessor");
        }
        target = *predecessors.at(target);
    }

    throw logic_error("Cyclic predecessor chain");
}

}  // namespace ev
