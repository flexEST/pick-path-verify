#include <charconv>
#include <functional>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Cost = long long;
constexpr Cost infinity = 1000000000000000LL;
using Edges = std::map<std::string, Cost>;
using Graph = std::map<std::string, Edges>;

Cost number(const std::string& s) {
    Cost x{};
    const auto parsed = std::from_chars(s.data(), s.data() + s.size(), x);
    if (parsed.ec != std::errc{} || parsed.ptr != s.data() + s.size() || x < 1 || x > 1000000000)
        throw std::runtime_error("distance must be an integer from 1 to 1000000000");
    return x;
}

Cost shortest(const Graph& g, const std::string& from, const std::string& to) {
    using Entry = std::pair<Cost, std::string>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
    std::map<std::string, Cost> distances{{from, 0}};
    pending.emplace(0, from);
    while (!pending.empty()) {
        const auto [cost, node] = pending.top();
        pending.pop();
        if (cost != distances.at(node)) continue;
        if (node == to) return cost;
        for (const auto& [next, weight] : g.at(node)) {
            const auto here = distances.find(next);
            if (here == distances.end() || cost + weight < here->second) {
                distances[next] = cost + weight;
                pending.emplace(cost + weight, next);
            }
        }
    }
    return infinity;
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: pick-path-verify SCENARIO\n";
        return 2;
    }
    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "cannot open scenario\n";
        return 2;
    }
    Graph graph;
    std::vector<std::string> picks, walk;
    std::string line;
    unsigned line_no = 0;
    try {
        while (std::getline(input, line)) {
            ++line_no;
            if (line_no > 100000 || line.size() > 8192) throw std::runtime_error("input limit exceeded");
            std::istringstream fields(line.substr(0, line.find('#')));
            std::string type, a, b, distance, extra;
            if (!(fields >> type)) continue;
            if (!(fields >> a)) throw std::runtime_error("missing identifier");
            if (a.size() > 64) throw std::runtime_error("identifier too long");
            if (type == "aisle") {
                if (!(fields >> b >> distance) || fields >> extra || b.size() > 64)
                    throw std::runtime_error("expected aisle FROM TO DISTANCE");
                if (!graph[a].emplace(b, number(distance)).second)
                    throw std::runtime_error("duplicate directed aisle");
                graph.try_emplace(b);
            } else if (type == "pick" || type == "walk") {
                if (fields >> extra) throw std::runtime_error("unexpected trailing field");
                (type == "pick" ? picks : walk).push_back(a);
            } else if (type == "node") {
                if (fields >> extra) throw std::runtime_error("unexpected trailing field");
                graph.try_emplace(a);
            } else {
                throw std::runtime_error("unknown record");
            }
        }
        if (!input.eof()) throw std::runtime_error("cannot read scenario");
        if (graph.empty() || walk.empty() || picks.empty())
            throw std::runtime_error("need a graph, a walk and at least one pick");
        if (picks.size() > 2000) throw std::runtime_error("too many pick stops");
        for (const auto& w : walk) if (!graph.count(w)) throw std::runtime_error("unknown walk node: " + w);
        for (const auto& p : picks) if (!graph.count(p)) throw std::runtime_error("unknown pick node: " + p);
    } catch (const std::exception& e) {
        std::cerr << "scenario (near line " << line_no << "): " << e.what() << '\n';
        return 2;
    }
    bool failed = false;
    std::vector<Cost> cumulative(walk.size());
    std::vector<unsigned> violations(walk.size());
    for (std::size_t i = 1; i < walk.size(); ++i) {
        const auto& edges = graph.at(walk[i - 1]);
        const auto edge = edges.find(walk[i]);
        cumulative[i] = cumulative[i - 1];
        violations[i] = violations[i - 1];
        if (edge == edges.end()) {
            ++violations[i];
            failed = true;
            std::cout << "INVALID_EDGE " << walk[i - 1] << " -> " << walk[i] << '\n';
        } else {
            cumulative[i] += edge->second;
        }
    }
    // Each matching visit consumes one required stop. A leg is benchmarked
    // against the required predecessor, even when one stop was not observed.
    std::size_t cursor = 0, previous_position = 0;
    std::string previous = walk.front();
    bool previous_observed = true;
    for (const auto& pick : picks) {
        auto pos = cursor;
        while (pos < walk.size() && walk[pos] != pick) ++pos;
        const bool observed = pos != walk.size();
        if (observed) cursor = pos + 1;
        else {
            failed = true;
            std::cout << "MISSING_PICK " << pick << '\n';
        }
        const Cost best = shortest(graph, previous, pick);
        std::cout << "LEG " << previous << " -> " << pick;
        if (best == infinity) {
            failed = true;
            std::cout << " unreachable";
        } else {
            std::cout << " shortest=" << best;
        }
        if (observed && previous_observed && violations[pos] == violations[previous_position]) {
            const auto actual = cumulative[pos] - cumulative[previous_position];
            std::cout << " walked=" << actual;
            if (best != infinity) std::cout << " excess=" << actual - best;
        } else {
            std::cout << " walked=unknown";
        }
        std::cout << '\n';
        previous = pick;
        previous_observed = observed;
        if (observed) previous_position = pos;
    }
    return failed ? 1 : 0;
}
