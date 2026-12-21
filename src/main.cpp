#include "data/NetworkLoader.h"
#include "services/RouteOptimizer.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

using namespace std;

namespace {

void printRoute(const ev::RouteOptimizer& optimizer, const string& source, const string& target) {
    const auto& graph = optimizer.graph();
    const auto route = optimizer.route(source, target);

    cout << graph.stations()[graph.resolve(source)].name << " -> "
         << graph.stations()[graph.resolve(target)].name << ": ";
    if (!route.reachable()) {
        cout << "No route\n";
        return;
    }

    for (size_t i = 0; i < route.stations.size(); ++i) {
        if (i > 0) {
            cout << " -> ";
        }
        cout << graph.stations()[route.stations[i]].id;
    }

    cout << " | " << route.energy << " kWh";
    if (route.energy < 0) {
        cout << " (net regenerative-energy recovery)";
    }
    cout << " | " << route.stations.size() - 1 << " road segments\n";
}

string formatEnergyCell(double value) {
    if (!isfinite(value)) {
        return "inf";
    }
    ostringstream out;
    out << fixed << setprecision(2) << value;
    string text = out.str();
    const size_t dot = text.find('.');
    if (dot != string::npos) {
        while (!text.empty() && text.back() == '0') {
            text.pop_back();
        }
        if (!text.empty() && text.back() == '.') {
            text.pop_back();
        }
    }
    if (text == "-0") {
        text = "0";
    }
    return text;
}

void printAllPairsTable(const ev::RouteOptimizer& optimizer) {
    const auto& stations = optimizer.graph().stations();
    const auto& distances = optimizer.allPairs().distances;
    const size_t n = stations.size();

    size_t labelWidth = 3;  // "kWh"
    vector<size_t> colWidths(n, 0);
    vector<vector<string>> cells(n, vector<string>(n));

    for (size_t i = 0; i < n; ++i) {
        labelWidth = max(labelWidth, stations[i].id.size());
        colWidths[i] = max(colWidths[i], stations[i].id.size());
        for (size_t j = 0; j < n; ++j) {
            cells[i][j] = formatEnergyCell(distances[i][j]);
            colWidths[j] = max(colWidths[j], cells[i][j].size());
        }
    }

    auto printRow = [&](const string& label, const auto& getCell) {
        cout << left << setw(static_cast<int>(labelWidth)) << label << " |";
        for (size_t j = 0; j < n; ++j) {
            cout << "  " << right << setw(static_cast<int>(colWidths[j])) << getCell(j);
        }
        cout << '\n';
    };

    printRow("kWh", [&](size_t j) { return stations[j].id; });

    size_t dataWidth = 0;
    for (size_t j = 0; j < n; ++j) {
        dataWidth += 2 + colWidths[j];
    }
    cout << string(labelWidth, '-') << "-+" << string(dataWidth, '-') << '\n';

    for (size_t i = 0; i < n; ++i) {
        printRow(stations[i].id, [&](size_t j) { return cells[i][j]; });
    }
}

}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 1 && argc != 3) {
            throw invalid_argument("Usage: ev_cli [stations.csv roads.csv]");
        }

        const string stationsPath = (argc == 3) ? argv[1] : "data/stations.csv";
        const string roadsPath = (argc == 3) ? argv[2] : "data/roads.csv";
        const ev::RouteOptimizer optimizer(ev::NetworkLoader::files(stationsPath, roadsPath));

        cout << fixed << setprecision(6)
             << "Electric Vehicle Route Optimizer\n"
             << "Commands: LIST_STATIONS LIST_EDGES ROUTE <id/name> <id/name> FROM <id/name> ALL_PAIRS EXIT\n"
             << "Quote names containing spaces.\n";

        string line;
        while (cout << "> " && getline(cin, line)) {
            try {
                istringstream input(line);
                string command;
                input >> command;
                if (command.empty()) {
                    continue;
                }

                string a;
                string b;
                if (command == "ROUTE" || command == "FROM") {
                    if (!(input >> quoted(a))) {
                        throw invalid_argument("Missing source");
                    }
                    if (command == "ROUTE" && !(input >> quoted(b))) {
                        throw invalid_argument("Missing destination");
                    }
                }

                string extra;
                if (input >> extra) {
                    throw invalid_argument("Unexpected command arguments");
                }

                if (command == "EXIT") {
                    break;
                } else if (command == "LIST_STATIONS") {
                    for (const auto& station : optimizer.graph().stations()) {
                        cout << station.id << " : " << station.name << '\n';
                    }
                } else if (command == "LIST_EDGES") {
                    for (const auto& road : optimizer.graph().roads()) {
                        cout << road.source << " -> " << road.destination
                             << " consumed=" << road.consumed
                             << " recovered=" << road.recovered
                             << " net=" << road.netEnergy() << " kWh";
                        if (road.netEnergy() < 0) {
                            cout << " (regenerative-energy recovery)";
                        }
                        cout << '\n';
                    }
                } else if (command == "ROUTE") {
                    printRoute(optimizer, a, b);
                } else if (command == "FROM") {
                    for (const auto& station : optimizer.graph().stations()) {
                        printRoute(optimizer, a, station.id);
                    }
                } else if (command == "ALL_PAIRS") {
                    printAllPairsTable(optimizer);
                } else {
                    throw invalid_argument("Unknown command: " + command);
                }
            } catch (const exception& error) {
                cout << "Error: " << error.what() << '\n';
            }
        }
    } catch (const exception& error) {
        cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
