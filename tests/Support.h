#pragma once

#include "algorithms/Johnson.h"
#include "ev/Numeric.h"
#include "utils/PathReconstruction.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace support {

inline ev::Graph vertices(std::size_t n) {
    ev::Graph graph;
    for (std::size_t i = 0; i < n; ++i) {
        graph.addStation({std::to_string(i), "Station " + std::to_string(i), ev::nullopt, ""});
    }
    return graph;
}

inline void edge(ev::Graph& graph, std::size_t u, std::size_t v, double weight) {
    graph.addRoad({std::to_string(u), std::to_string(v), std::max(weight, 0.0), std::max(-weight, 0.0)});
}

// Reference Floyd-Warshall implementation kept completely separate from Johnson/Bellman-Ford.
inline std::vector<std::vector<double>> floyd(const ev::Graph& graph) {
    const auto n = graph.size();
    std::vector<std::vector<double>> d(n, std::vector<double>(n, ev::infinity));
    for (std::size_t i = 0; i < n; ++i) {
        d[i][i] = 0;
    }
    for (const auto& e : graph.edges()) {
        d[e.from][e.to] = std::min(d[e.from][e.to], e.weight);
    }

    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = 0; j < n; ++j) {
                if (std::isfinite(d[i][k]) && std::isfinite(d[k][j])) {
                    d[i][j] = std::min(d[i][j], d[i][k] + d[k][j]);
                }
            }
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        if (d[i][i] < -ev::epsilon) {
            throw std::domain_error("Floyd negative cycle");
        }
    }
    return d;
}

inline bool equal(double a, double b) {
    return (std::isinf(a) || std::isinf(b)) ? (a == b) : (std::abs(a - b) <= 1e-8);
}

inline void compare(const std::vector<std::vector<double>>& a, const std::vector<std::vector<double>>& b) {
    if (a.size() != b.size()) {
        throw std::runtime_error("Matrix size mismatch");
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].size() != b[i].size()) {
            throw std::runtime_error("Row size mismatch");
        }
        for (std::size_t j = 0; j < a[i].size(); ++j) {
            if (!equal(a[i][j], b[i][j])) {
                throw std::runtime_error("Distance mismatch");
            }
        }
    }
}

inline void validatePaths(const ev::Graph& graph, const ev::AllPairsResult& result) {
    for (std::size_t s = 0; s < graph.size(); ++s) {
        for (std::size_t t = 0; t < graph.size(); ++t) {
            const auto path = ev::reconstructPath(s, t, result.distances[s], result.predecessors[s]);
            if (path.empty()) {
                if (std::isfinite(result.distances[s][t])) {
                    throw std::runtime_error("Missing reachable path");
                }
                continue;
            }

            double total = 0;
            for (std::size_t i = 1; i < path.size(); ++i) {
                double weight = ev::infinity;
                for (const auto& e : graph.adjacency()[path[i - 1]]) {
                    if (e.to == path[i]) {
                        weight = std::min(weight, e.weight);
                    }
                }
                if (!std::isfinite(weight)) {
                    throw std::runtime_error("Path uses nonexistent edge");
                }
                total += weight;
            }

            if (!equal(total, result.distances[s][t])) {
                throw std::runtime_error("Path energy mismatch");
            }
        }
    }
}

// Builds a random graph with negative edges but no negative cycles by deriving
// weights from integer vertex potentials (cycle weights telescope to >= 0).
inline ev::Graph synthetic(std::size_t n, std::uint32_t seed = 42) {
    auto graph = vertices(n);
    if (n < 2) {
        return graph;
    }

    auto next = [&]() {
        seed = 1664525U * seed + 1013904223U;
        return seed;
    };

    std::vector<double> potential(n);
    for (auto& p : potential) {
        p = static_cast<double>(next() % 31U) - 15;
    }

    for (std::size_t u = 0; u < n; ++u) {
        for (std::size_t k = 0; k < 4; ++k) {
            const auto v = (k == 0) ? (u + 1) % n : static_cast<std::size_t>(next()) % n;
            const double base = static_cast<double>(next() % 20U);
            edge(graph, u, v, base - potential[u] + potential[v]);
        }
    }
    return graph;
}

}  // namespace support
