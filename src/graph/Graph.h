#pragma once

#include "models/ChargingStation.h"
#include "models/RoadSegment.h"

#include <cstddef>
#include <unordered_map>
#include <vector>

namespace ev {

struct Edge {
    std::size_t from;
    std::size_t to;
    double weight;
};

class Graph {
public:
    void addStation(ChargingStation station);
    void addRoad(const RoadSegment& road);

    std::size_t index(const std::string& id) const;
    std::size_t resolve(const std::string& idOrName) const;

    std::size_t size() const { return stations_.size(); }
    const std::vector<ChargingStation>& stations() const { return stations_; }
    const std::vector<Edge>& edges() const { return edges_; }
    const std::vector<RoadSegment>& roads() const { return roads_; }
    const std::vector<std::vector<Edge>>& adjacency() const { return adjacency_; }

private:
    std::vector<ChargingStation> stations_;
    std::unordered_map<std::string, std::size_t> ids_;
    std::vector<Edge> edges_;
    std::vector<RoadSegment> roads_;
    std::vector<std::vector<Edge>> adjacency_;
};

}  // namespace ev
