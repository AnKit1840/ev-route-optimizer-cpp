#include "Support.h"
#include "algorithms/Dijkstra.h"
#include "data/NetworkLoader.h"
#include "services/RouteOptimizer.h"

#include <functional>
#include <iostream>
#include <sstream>

using namespace std;

namespace {

void require(bool condition) {
    if (!condition) {
        throw runtime_error("Requirement failed");
    }
}

template <class Exception, class F>
void rejects(F action) {
    try {
        action();
    } catch (const Exception&) {
        return;
    }
    throw runtime_error("Expected exception was not thrown");
}

// CLRS Johnson's algorithm example graph (5 vertices, mixed positive/negative edges).
ev::Graph example() {
    auto g = support::vertices(5);
    support::edge(g, 0, 1, 3);
    support::edge(g, 0, 2, 8);
    support::edge(g, 0, 4, -4);
    support::edge(g, 1, 3, 1);
    support::edge(g, 1, 4, 7);
    support::edge(g, 2, 1, 4);
    support::edge(g, 3, 0, 2);
    support::edge(g, 3, 2, -5);
    support::edge(g, 4, 3, 6);
    return g;
}

}  // namespace

int main(int argc, char** argv) {
    size_t passed = 0;
    size_t failed = 0;

    const auto test = [&](const string& name, const function<void()>& run) {
        if (argc == 2 && name.find(argv[1]) == string::npos) {
            return;
        }
        try {
            run();
            ++passed;
            cout << "PASS " << name << '\n';
        } catch (const exception& error) {
            ++failed;
            cerr << "FAIL " << name << ": " << error.what() << '\n';
        }
    };

    test("graph.empty", [] {
        ev::Graph g;
        require(g.size() == 0 && ev::Johnson::run(g).distances.empty());
    });

    test("graph.single", [] {
        auto g = support::vertices(1);
        const auto r = ev::Johnson::run(g);
        require(r.distances[0][0] == 0);
        support::validatePaths(g, r);
    });

    test("graph.validation", [] {
        auto g = support::vertices(3);
        require(g.size() == 3);
        rejects<invalid_argument>([&] { g.addStation({"0", "Duplicate", ev::nullopt, ""}); });
        rejects<invalid_argument>([&] { support::edge(g, 0, 9, 1); });
        rejects<invalid_argument>([&] { g.addRoad({"0", "1", -1, 0}); });
        rejects<invalid_argument>([&] { g.addRoad({"0", "1", ev::infinity, 0}); });
        rejects<invalid_argument>([&] { g.addStation({"bad", "Bad", make_pair(91.0, 0.0), ""}); });
        support::edge(g, 0, 1, 2);
        require(g.adjacency()[1].empty());
    });

    test("bellman.positive_negative_disconnected", [] {
        auto g = support::vertices(4);
        support::edge(g, 0, 1, 4);
        support::edge(g, 1, 2, -6);
        support::edge(g, 0, 2, 1);
        const auto r = ev::BellmanFord::run(g, 0);
        require(r.distances[2] == -2 && isinf(r.distances[3]));
        require(ev::reconstructPath(0, 2, r.distances, r.predecessors) == vector<size_t>({0, 1, 2}));
    });

    test("bellman.positive", [] {
        auto g = support::vertices(3);
        support::edge(g, 0, 1, 2);
        support::edge(g, 1, 2, 3);
        require(ev::BellmanFord::run(g, 0).distances[2] == 5);
    });

    test("bellman.connected_cycle", [] {
        auto g = support::vertices(2);
        support::edge(g, 0, 1, -2);
        support::edge(g, 1, 0, 1);
        rejects<domain_error>([&] { ev::BellmanFord::run(g, 0); });
    });

    test("bellman.global_disconnected_cycle", [] {
        auto g = support::vertices(4);
        support::edge(g, 2, 3, -2);
        support::edge(g, 3, 2, 1);
        require(isinf(ev::BellmanFord::run(g, 0).distances[2]));
        rejects<domain_error>([&] { ev::BellmanFord::potentials(g); });
        rejects<domain_error>([&] { ev::Johnson::run(g); });
    });

    test("dijkstra.positive_zero_stale_path", [] {
        auto g = support::vertices(5);
        support::edge(g, 0, 1, 10);
        support::edge(g, 0, 2, 1);
        support::edge(g, 2, 1, 0);
        support::edge(g, 1, 3, 2);
        support::edge(g, 3, 2, 0);
        const auto r = ev::Dijkstra::run(g.adjacency(), 0);
        require(r.distances[3] == 3 && isinf(r.distances[4]));
        require(ev::reconstructPath(0, 3, r.distances, r.predecessors) == vector<size_t>({0, 2, 1, 3}));
        require(ev::reconstructPath(0, 4, r.distances, r.predecessors).empty());
    });

    test("dijkstra.reject_negative_even_unreachable", [] {
        auto g = support::vertices(3);
        support::edge(g, 1, 2, -0.1);
        rejects<invalid_argument>([&] { ev::Dijkstra::run(g.adjacency(), 0); });
    });

    test("algorithms.invalid_source", [] {
        ev::Graph g;
        rejects<out_of_range>([&] { ev::Dijkstra::run(g.adjacency(), 0); });
        rejects<out_of_range>([&] { ev::BellmanFord::run(g, 0); });
    });

    test("johnson.hand_calculated_matrix", [] {
        const auto g = example();
        const auto r = ev::Johnson::run(g);
        support::compare(r.distances, {
            {0, 1, -3, 2, -4},
            {3, 0, -4, 1, -1},
            {7, 4, 0, 5, 3},
            {2, -1, -5, 0, -2},
            {8, 5, 1, 6, 0}
        });
        support::compare(r.distances, support::floyd(g));
        support::validatePaths(g, r);
    });

    test("johnson.positive_disconnected_parallel", [] {
        auto g = support::vertices(4);
        support::edge(g, 0, 1, 5);
        support::edge(g, 0, 1, 2);
        support::edge(g, 1, 2, 3);
        const auto r = ev::Johnson::run(g);
        require(r.distances[0][2] == 5 && isinf(r.distances[2][0]));
        support::compare(r.distances, support::floyd(g));
        support::validatePaths(g, r);
    });

    test("johnson.floating_negative_better", [] {
        auto g = support::vertices(3);
        support::edge(g, 0, 1, 0.3);
        support::edge(g, 1, 2, -0.2);
        support::edge(g, 0, 2, 0.2);
        const auto r = ev::Johnson::run(g);
        require(support::equal(r.distances[0][2], 0.1));
        support::validatePaths(g, r);
    });

    test("johnson.self_loops_zero_cycles", [] {
        auto g = support::vertices(2);
        support::edge(g, 0, 0, 0);
        support::edge(g, 0, 1, 0);
        support::edge(g, 1, 0, 0);
        support::validatePaths(g, ev::Johnson::run(g));

        support::edge(g, 1, 1, -1);
        rejects<domain_error>([&] { ev::Johnson::run(g); });
    });

    test("johnson.deterministic_cross_validation", [] {
        for (uint32_t seed = 1; seed <= 25; ++seed) {
            const auto g = support::synthetic(18, seed);
            const auto r = ev::Johnson::run(g);
            support::compare(r.distances, support::floyd(g));
            support::validatePaths(g, r);
        }
    });

    test("paths.corruption", [] {
        rejects<logic_error>([] { ev::reconstructPath(0, 1, {0, 1}, {ev::nullopt, 1}); });
    });

    test("service.ids_names_no_path_snapshot", [] {
        auto g = support::vertices(3);
        support::edge(g, 0, 1, -1);
        ev::RouteOptimizer service(g);
        support::edge(g, 1, 2, 1);  // Mutating the caller's graph shouldn't affect the service snapshot.

        require(service.route("Station 0", "1").energy == -1);
        require(!service.route("0", "2").reachable());
        require(service.from("0").size() == 3);
        rejects<invalid_argument>([&] { service.route("unknown", "0"); });
    });

    test("service.ambiguous_names", [] {
        ev::Graph g;
        g.addStation({"A", "Same", ev::nullopt, ""});
        g.addStation({"B", "Same", ev::nullopt, ""});
        rejects<invalid_argument>([&] { g.resolve("Same"); });
        require(g.resolve("A") == 0);
    });

    test("loader.sample", [] {
        const auto g = ev::NetworkLoader::files("data/stations.csv", "data/roads.csv");
        require(g.size() == 12 && g.edges().size() == 17);
        const ev::RouteOptimizer service(g);
        require(service.route("A", "B").energy == -1.5);
        require(!service.route("A", "J").reachable());
        support::compare(service.allPairs().distances, support::floyd(g));
        support::validatePaths(g, service.allPairs());
    });

    test("loader.malformed", [] {
        const string header = "id,name,latitude,longitude,metadata\n";
        for (const auto& bad : {"A,Name,1,,\n", "A,Name,nan,2,\n", "A,Name,,,\nA,Again,,,\n", "A,Name,1x,2,\n", "A,Name\n"}) {
            istringstream s(header + bad);
            istringstream r("source,destination,consumed_kwh,recovered_kwh\n");
            rejects<invalid_argument>([&] { ev::NetworkLoader::load(s, r); });
        }
        for (const auto& bad : {"A,Z,1,0\n", "A,A,-1,0\n", "A,A,nan,0\n", "A,A,1x,0\n", "A,A,1\n"}) {
            istringstream s(header + "A,Name,,,\n");
            istringstream r(string("source,destination,consumed_kwh,recovered_kwh\n") + bad);
            rejects<invalid_argument>([&] { ev::NetworkLoader::load(s, r); });
        }
        istringstream s("bad\n");
        istringstream r;
        rejects<invalid_argument>([&] { ev::NetworkLoader::load(s, r); });
        rejects<runtime_error>([] { ev::NetworkLoader::files("missing-stations.csv", "missing-roads.csv"); });
    });

    test("arithmetic.overflow", [] {
        auto g = support::vertices(3);
        support::edge(g, 0, 1, 1e308);
        support::edge(g, 1, 2, 1e308);
        rejects<overflow_error>([&] { ev::Johnson::run(g); });
    });

    cout << passed << " passed, " << failed << " failed\n";
    return (failed == 0 && passed != 0) ? 0 : 1;
}
