#include "data/NetworkLoader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace ev {
namespace {

string trim(const string& value) {
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == string::npos) {
        return "";
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

vector<string> split(const string& line) {
    vector<string> fields;
    size_t begin = 0;
    while (true) {
        const auto end = line.find(',', begin);
        const auto len = (end == string::npos) ? end : end - begin;
        fields.push_back(trim(line.substr(begin, len)));
        if (end == string::npos) {
            break;
        }
        begin = end + 1;
    }
    return fields;
}

double parseNumber(const string& value) {
    size_t used = 0;
    const double result = stod(value, &used);
    if (used != value.size()) {
        throw invalid_argument("Invalid number: " + value);
    }
    return result;
}

template <class Consumer>
void parseRows(istream& input, const string& header, const string& label, Consumer consume) {
    string line;
    size_t lineNumber = 1;
    if (!getline(input, line) || trim(line) != header) {
        throw invalid_argument(label + ": invalid/missing header");
    }

    while (getline(input, line)) {
        ++lineNumber;
        const auto trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#') {
            continue;
        }
        try {
            consume(split(line));
        } catch (const exception& error) {
            throw invalid_argument(label + " line " + to_string(lineNumber) + ": " + error.what());
        }
    }

    if (input.bad()) {
        throw runtime_error(label + ": read failure");
    }
}

}  // namespace

Graph NetworkLoader::load(istream& stations, istream& roads) {
    Graph graph;

    parseRows(stations, "id,name,latitude,longitude,metadata", "stations", [&](const vector<string>& f) {
        if (f.size() != 5) {
            throw invalid_argument("Expected 5 fields");
        }
        ChargingStation station{f[0], f[1], nullopt, f[4]};
        if (f[2].empty() != f[3].empty()) {
            throw invalid_argument("Both coordinates are required together");
        }
        if (!f[2].empty()) {
            station.coordinates = make_pair(parseNumber(f[2]), parseNumber(f[3]));
        }
        graph.addStation(move(station));
    });

    parseRows(roads, "source,destination,consumed_kwh,recovered_kwh", "roads", [&](const vector<string>& f) {
        if (f.size() != 4) {
            throw invalid_argument("Expected 4 fields");
        }
        graph.addRoad({f[0], f[1], parseNumber(f[2]), parseNumber(f[3])});
    });

    return graph;
}

Graph NetworkLoader::files(const string& stations, const string& roads) {
    ifstream s(stations);
    ifstream r(roads);
    if (!s) {
        throw runtime_error("Cannot open stations file: " + stations);
    }
    if (!r) {
        throw runtime_error("Cannot open roads file: " + roads);
    }
    return load(s, r);
}

}  // namespace ev
