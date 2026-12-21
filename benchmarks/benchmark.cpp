#include "Support.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

int main(int argc, char** argv) {
    try {
        if (argc > 2) {
            throw invalid_argument("Usage: ev_benchmark [output.csv]");
        }

        ofstream file(argc == 2 ? argv[1] : "benchmarks/results.csv");
        if (!file) {
            throw runtime_error("Cannot open benchmark output");
        }

        file << "vertices,edges,algorithm,milliseconds,correctness_validation,passed\n";

        const auto report = [&](size_t n, size_t edges, const string& algorithm,
                                double ms, const string& validation) {
            file << n << ',' << edges << ',' << algorithm << ','
                 << fixed << setprecision(3) << ms << ','
                 << validation << ",true\n";
            cout << n << " vertices " << edges << " edges "
                 << algorithm << " " << ms << " ms validated: " << validation << '\n';
        };

        for (size_t n : {50U, 100U, 250U, 500U, 1000U}) {
            const auto graph = support::synthetic(n);

            const auto start = chrono::steady_clock::now();
            const auto result = ev::Johnson::run(graph);
            const auto end = chrono::steady_clock::now();
            const double ms = chrono::duration<double, milli>(end - start).count();

            support::validatePaths(graph, result);

            if (n <= 250) {
                const auto fwStart = chrono::steady_clock::now();
                const auto oracle = support::floyd(graph);
                const double fwMs = chrono::duration<double, milli>(
                    chrono::steady_clock::now() - fwStart).count();

                support::compare(result.distances, oracle);
                report(n, graph.edges().size(), "Johnson", ms, "Floyd-all-pairs+all-paths");
                report(n, graph.edges().size(), "Floyd-Warshall", fwMs, "Johnson-all-pairs");
            } else {
                for (size_t s : {size_t{0}, n / 2, n - 1}) {
                    const auto oracle = ev::BellmanFord::run(graph, s);
                    support::compare({result.distances[s]}, {oracle.distances});
                }
                report(n, graph.edges().size(), "Johnson", ms, "Bellman-Ford-3-sources+all-paths");
            }
        }

        if (!file) {
            throw runtime_error("Benchmark output write failed");
        }
    } catch (const exception& error) {
        cerr << error.what() << '\n';
        return 1;
    }
}
