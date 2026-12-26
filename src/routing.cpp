#include "neurogrid/neurogrid.hpp"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <queue>
#include <stdexcept>
#include <tuple>

namespace neurogrid {
namespace {
struct Entry { Tick score{}; Tick cost{}; int node{}; };
struct Later { bool operator()(const Entry& a, const Entry& b) const noexcept {
  return std::tie(a.score, a.cost, a.node) > std::tie(b.score, b.cost, b.node);
}};
std::vector<int> reconstruct(const std::map<int, int>& parent, int start, int goal) {
  std::vector<int> path{goal};
  int cursor = goal;
  while (cursor != start) {
    const auto it = parent.find(cursor);
    if (it == parent.end()) return {};
    cursor = it->second;
    path.push_back(cursor);
  }
  std::reverse(path.begin(), path.end());
  return path;
}
struct Ratio { std::uint64_t numerator{}; std::uint64_t denominator{1}; };
std::uint64_t coordinate_distance(const Node& first, const Node& second) {
  const auto dx = std::llabs(static_cast<long long>(first.x) - second.x);
  const auto dy = std::llabs(static_cast<long long>(first.y) - second.y);
  return static_cast<std::uint64_t>(dx) + static_cast<std::uint64_t>(dy);
}
Ratio heuristic_ratio(const Network& network) {
  Ratio ratio{};
  bool found = false;
  for (const auto& [id, unused] : network.nodes()) {
    (void)unused;
    for (const auto& edge : network.outgoing(id)) {
      const auto& from = network.node(edge.from);
      const auto& to = network.node(edge.to);
      const std::uint64_t distance = coordinate_distance(from, to);
      if (distance == 0) continue;
      const auto numerator = static_cast<std::uint64_t>(edge.travel_time);
      if (!found || numerator * ratio.denominator < ratio.numerator * distance) {
        ratio = {numerator, distance};
        found = true;
      }
    }
  }
  return found ? ratio : Ratio{};
}
Tick heuristic(const Network& network, int node_id, int goal, Ratio ratio) {
  if (ratio.numerator == 0) return 0;
  const std::uint64_t distance = coordinate_distance(network.node(node_id), network.node(goal));
  const std::uint64_t value = ratio.numerator * distance / ratio.denominator;
  return value > static_cast<std::uint64_t>(std::numeric_limits<Tick>::max())
             ? std::numeric_limits<Tick>::max() : static_cast<Tick>(value);
}
}

RouteResult shortest_path(const Network& network, int start, int goal,
                          RouteAlgorithm algorithm, bool emergency) {
  if (!network.has_node(start) || !network.has_node(goal)) throw std::invalid_argument("route endpoint does not exist");
  std::priority_queue<Entry, std::vector<Entry>, Later> open;
  const Ratio ratio = algorithm == RouteAlgorithm::AStar ? heuristic_ratio(network) : Ratio{};
  std::map<int, Tick> best;
  std::map<int, int> parent;
  best[start] = 0;
  open.push({algorithm == RouteAlgorithm::AStar ? heuristic(network, start, goal, ratio) : 0, 0, start});
  std::size_t expanded = 0;
  while (!open.empty()) {
    const Entry current = open.top(); open.pop();
    if (best.at(current.node) != current.cost) continue;
    ++expanded;
    if (current.node == goal) return {true, reconstruct(parent, start, goal), current.cost, expanded};
    for (const Edge& edge : network.outgoing(current.node)) {
      const Tick weight = static_cast<Tick>(edge.travel_time) +
                          (emergency ? edge.emergency_delay : edge.signal_delay);
      if (weight > std::numeric_limits<Tick>::max() - current.cost) continue;
      const Tick candidate = current.cost + weight;
      const auto it = best.find(edge.to);
      const auto old_parent = parent.find(edge.to);
      if (it == best.end() || candidate < it->second ||
          (candidate == it->second && (old_parent == parent.end() || current.node < old_parent->second))) {
        best[edge.to] = candidate;
        parent[edge.to] = current.node;
        const Tick h = algorithm == RouteAlgorithm::AStar ? heuristic(network, edge.to, goal, ratio) : 0;
        const Tick score = h > std::numeric_limits<Tick>::max() - candidate
                               ? std::numeric_limits<Tick>::max() : candidate + h;
        open.push({score, candidate, edge.to});
      }
    }
  }
  return {false, {}, 0, expanded};
}

RouteResult time_dependent_path(const Network& network, const EdgeTimeProfiles& profiles,
                                int start, int goal, Tick departure, Tick horizon) {
  if (!network.has_node(start) || !network.has_node(goal)) throw std::invalid_argument("route endpoint does not exist");
  if (departure < 0 || horizon < departure) throw std::invalid_argument("invalid route time horizon");
  for (const auto& [key, durations] : profiles) {
    if (durations.empty()) throw std::invalid_argument("time profile cannot be empty");
    for (const int duration : durations) if (duration <= 0) throw std::invalid_argument("travel durations must be positive");
    for (std::size_t t = 0; t + 1 < durations.size(); ++t) {
      if (static_cast<Tick>(t) + durations[t] > static_cast<Tick>(t + 1) + durations[t + 1])
        throw std::invalid_argument("time profile violates FIFO arrival order");
    }
    if (!network.has_node(key.first) || !network.has_node(key.second))
      throw std::invalid_argument("time profile edge does not exist");
    const auto& outgoing = network.outgoing(key.first);
    if (std::none_of(outgoing.begin(), outgoing.end(), [&](const Edge& edge) { return edge.to == key.second; }))
      throw std::invalid_argument("time profile edge does not exist");
  }
  struct TimedEntry { Tick arrival{}; int node{}; };
  struct TimedLater { bool operator()(const TimedEntry& a, const TimedEntry& b) const noexcept {
    return std::tie(a.arrival, a.node) > std::tie(b.arrival, b.node);
  }};
  std::priority_queue<TimedEntry, std::vector<TimedEntry>, TimedLater> open;
  std::map<int, Tick> arrival;
  std::map<int, int> parent;
  arrival[start] = departure; open.push({departure, start});
  std::size_t expanded = 0;
  while (!open.empty()) {
    const auto current = open.top(); open.pop();
    if (arrival.at(current.node) != current.arrival) continue;
    ++expanded;
    if (current.node == goal) return {true, reconstruct(parent, start, goal), current.arrival - departure, expanded};
    if (current.arrival > horizon) continue;
    for (const Edge& edge : network.outgoing(current.node)) {
      const auto profile_it = profiles.find({edge.from, edge.to});
      Tick duration = static_cast<Tick>(edge.travel_time) + edge.signal_delay;
      if (profile_it != profiles.end()) {
        const auto index = static_cast<std::size_t>(std::min<Tick>(current.arrival,
                                        static_cast<Tick>(profile_it->second.size() - 1)));
        duration = profile_it->second[index];
      }
      if (duration > horizon - current.arrival) continue;
      const Tick candidate = current.arrival + duration;
      const auto it = arrival.find(edge.to);
      const auto old_parent = parent.find(edge.to);
      if (it == arrival.end() || candidate < it->second ||
          (candidate == it->second && (old_parent == parent.end() || current.node < old_parent->second))) {
        arrival[edge.to] = candidate; parent[edge.to] = current.node; open.push({candidate, edge.to});
      }
    }
  }
  return {false, {}, 0, expanded};
}

}  // namespace neurogrid
