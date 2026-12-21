#include "graph/Graph.h"

#include <cmath>
#include <stdexcept>

using namespace std;

namespace ev {

void Graph::addStation(ChargingStation station) {
    if (station.id.empty() || station.name.empty()) {
        throw invalid_argument("Empty station ID/name");
    }
    if (ids_.count(station.id)) {
        throw invalid_argument("Duplicate station ID: " + station.id);
    }
    if (station.coordinates) {
        const double lat = station.coordinates->first;
        const double lon = station.coordinates->second;
        if (!isfinite(lat) || !isfinite(lon) || abs(lat) > 90 || abs(lon) > 180) {
            throw invalid_argument("Invalid coordinates: " + station.id);
        }
    }

    ids_.emplace(station.id, size());
    stations_.push_back(move(station));
    adjacency_.emplace_back();
}

size_t Graph::index(const string& id) const {
    const auto it = ids_.find(id);
    if (it == ids_.end()) {
        throw invalid_argument("Unknown station ID: " + id);
    }
    return it->second;
}

size_t Graph::resolve(const string& value) const {
    const auto id = ids_.find(value);
    if (id != ids_.end()) {
        return id->second;
    }

    Optional<size_t> found;
    for (size_t i = 0; i < size(); ++i) {
        if (stations_[i].name == value) {
            if (found) {
                throw invalid_argument("Ambiguous station name; use an ID: " + value);
            }
            found = i;
        }
    }

    if (!found) {
        throw invalid_argument("Unknown station: " + value);
    }
    return *found;
}

void Graph::addRoad(const RoadSegment& road) {
    const auto from = index(road.source);
    const auto to = index(road.destination);
    if (!isfinite(road.consumed) || !isfinite(road.recovered) ||
        road.consumed < 0 || road.recovered < 0) {
        throw invalid_argument("Road energy must be finite and nonnegative");
    }

    const Edge edge{from, to, road.netEnergy()};
    edges_.push_back(edge);
    roads_.push_back(road);
    adjacency_[from].push_back(edge);
}

}  // namespace ev
