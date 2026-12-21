#include "services/RouteOptimizer.h"

#include "utils/PathReconstruction.h"

using namespace std;

namespace ev {

RouteOptimizer::RouteOptimizer(Graph graph)
    : graph_(move(graph)), result_(Johnson::run(graph_)) {}

Route RouteOptimizer::route(const string& source, const string& target) const {
    const auto s = graph_.resolve(source);
    const auto t = graph_.resolve(target);
    return {
        reconstructPath(s, t, result_.distances[s], result_.predecessors[s]),
        result_.distances[s][t]
    };
}

vector<Route> RouteOptimizer::from(const string& source) const {
    vector<Route> routes;
    routes.reserve(graph_.size());
    for (const auto& station : graph_.stations()) {
        routes.push_back(route(source, station.id));
    }
    return routes;
}

}  // namespace ev
