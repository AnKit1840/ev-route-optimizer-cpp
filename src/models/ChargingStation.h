#pragma once

#include "ev/Optional.h"

#include <string>
#include <utility>

namespace ev {

struct ChargingStation {
    std::string id;
    std::string name;
    Optional<std::pair<double, double>> coordinates;
    std::string metadata;
};

}  // namespace ev
