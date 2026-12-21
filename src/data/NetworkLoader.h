#pragma once

#include "graph/Graph.h"

#include <istream>

namespace ev {

class NetworkLoader {
public:
    static Graph load(std::istream& stations, std::istream& roads);
    static Graph files(const std::string& stations, const std::string& roads);
};

}  // namespace ev
