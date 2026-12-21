#pragma once

#include <string>

namespace ev {

struct RoadSegment {
    std::string source;
    std::string destination;
    double consumed;
    double recovered;

    double netEnergy() const { return consumed - recovered; }
};

}  // namespace ev
