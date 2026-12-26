#include "neurogrid/neurogrid.hpp"

#include <algorithm>
#include <stdexcept>
#include <tuple>

namespace neurogrid {

void Network::add_node(Node node_value) {
  if (nodes_.contains(node_value.id)) throw std::invalid_argument("duplicate node id");
  nodes_.emplace(node_value.id, node_value);
  adjacency_.emplace(node_value.id, std::vector<Edge>{});
}

void Network::add_edge(Edge edge) {
  if (!has_node(edge.from) || !has_node(edge.to)) throw std::invalid_argument("edge endpoint does not exist");
  if (edge.travel_time <= 0 || edge.signal_delay < 0 || edge.emergency_delay < 0)
    throw std::invalid_argument("edge times must be positive and delays nonnegative");
  auto& list = adjacency_.at(edge.from);
  list.push_back(edge);
  std::sort(list.begin(), list.end(), [](const Edge& a, const Edge& b) {
    return std::tie(a.to, a.travel_time, a.signal_delay, a.emergency_delay) <
           std::tie(b.to, b.travel_time, b.signal_delay, b.emergency_delay);
  });
  ++edge_count_;
}

bool Network::has_node(int id) const noexcept { return nodes_.contains(id); }
const Node& Network::node(int id) const {
  const auto it = nodes_.find(id);
  if (it == nodes_.end()) throw std::out_of_range("unknown node id");
  return it->second;
}
const std::vector<Edge>& Network::outgoing(int id) const {
  const auto it = adjacency_.find(id);
  if (it == adjacency_.end()) throw std::out_of_range("unknown node id");
  return it->second;
}

void Intersection::add_movement(Movement movement) {
  if (movements_.contains(movement.id)) throw std::invalid_argument("duplicate movement id");
  movements_.emplace(movement.id, movement);
}
void Intersection::add_phase(Phase phase_value) {
  if (phases_.contains(phase_value.id)) throw std::invalid_argument("duplicate phase id");
  if (phase_value.min_green <= 0 || phase_value.max_green < phase_value.min_green ||
      phase_value.fixed_green < phase_value.min_green || phase_value.fixed_green > phase_value.max_green ||
      phase_value.yellow < 0 || phase_value.all_red < 0)
    throw std::invalid_argument("invalid phase timing");
  std::set<int> unique_movements;
  for (const int movement_id : phase_value.movements) {
    if (!movements_.contains(movement_id)) throw std::invalid_argument("phase references unknown movement");
    if (!unique_movements.insert(movement_id).second) throw std::invalid_argument("phase repeats a movement");
  }
  phases_.emplace(phase_value.id, std::move(phase_value));
}
void Intersection::add_conflict(int first, int second) {
  if (!movements_.contains(first) || !movements_.contains(second) || first == second)
    throw std::invalid_argument("invalid movement conflict");
  conflicts_.insert(std::minmax(first, second));
}
void Intersection::allow_transition(int from, int to) {
  if (!phases_.contains(from) || !phases_.contains(to) || from == to)
    throw std::invalid_argument("invalid phase transition");
  transitions_.emplace(from, to);
}
void Intersection::set_pedestrian_clearance(int ticks) {
  if (ticks < 0) throw std::invalid_argument("pedestrian clearance cannot be negative");
  pedestrian_clearance_ = ticks;
}
const Phase& Intersection::phase(int id) const {
  const auto it = phases_.find(id);
  if (it == phases_.end()) throw std::out_of_range("unknown phase id");
  return it->second;
}
bool Intersection::movements_conflict(int a, int b) const noexcept {
  return conflicts_.contains(std::minmax(a, b));
}
bool Intersection::transition_allowed(int from, int to) const noexcept {
  return transitions_.empty() || transitions_.contains({from, to});
}

Network sample_network() {
  Network network;
  for (int y = 0; y < 3; ++y) for (int x = 0; x < 3; ++x) {
    const int id = y * 3 + x;
    network.add_node({id, x, y});
  }
  for (int y = 0; y < 3; ++y) for (int x = 0; x < 3; ++x) {
    const int id = y * 3 + x;
    if (x < 2) { network.add_edge({id, id + 1, 4, 1, 0}); network.add_edge({id + 1, id, 4, 1, 0}); }
    if (y < 2) { network.add_edge({id, id + 3, 4, 1, 0}); network.add_edge({id + 3, id, 4, 1, 0}); }
  }
  return network;
}

Network grid_network(int rows, int columns, std::uint64_t seed) {
  if (rows <= 0 || columns <= 0 || rows > 10000 || columns > 10000 ||
      static_cast<long long>(rows) * columns > 1000000)
    throw std::invalid_argument("grid dimensions must be positive, at most 10000 per side, and at most 1000000 cells");
  Network network;
  for (int y = 0; y < rows; ++y) for (int x = 0; x < columns; ++x)
    network.add_node({y * columns + x, x, y});
  std::uint64_t state = seed == 0 ? 0x9E3779B97F4A7C15ULL : seed;
  const auto next_cost = [&state]() {
    state ^= state << 13U;
    state ^= state >> 7U;
    state ^= state << 17U;
    return 1 + static_cast<int>(state % 3U);
  };
  for (int y = 0; y < rows; ++y) for (int x = 0; x < columns; ++x) {
    const int id = y * columns + x;
    if (x + 1 < columns) {
      const int time = next_cost();
      network.add_edge({id, id + 1, time, 0, 0});
      network.add_edge({id + 1, id, time, 0, 0});
    }
    if (y + 1 < rows) {
      const int time = next_cost();
      network.add_edge({id, id + columns, time, 0, 0});
      network.add_edge({id + columns, id, time, 0, 0});
    }
  }
  return network;
}

Intersection four_way_intersection() {
  Intersection intersection;
  for (int movement = 0; movement < 4; ++movement) intersection.add_movement({movement, movement, false});
  intersection.add_phase({0, {0, 2}, 5, 30, 15, 3, 1});
  intersection.add_phase({1, {1, 3}, 5, 30, 15, 3, 1});
  intersection.add_conflict(0, 1);
  intersection.add_conflict(0, 3);
  intersection.add_conflict(2, 1);
  intersection.add_conflict(2, 3);
  intersection.set_pedestrian_clearance(2);
  return intersection;
}

std::string controller_name(Controller controller) {
  return controller == Controller::FixedTime ? "fixed" : "max-pressure";
}
Controller parse_controller(const std::string& value) {
  if (value == "fixed") return Controller::FixedTime;
  if (value == "max-pressure") return Controller::MaxPressure;
  throw std::invalid_argument("controller must be 'fixed' or 'max-pressure'");
}
std::string scenario_name(Scenario scenario) {
  return scenario == Scenario::MorningPeak ? "morning-peak" : "balanced";
}
Scenario parse_scenario(const std::string& value) {
  if (value == "balanced") return Scenario::Balanced;
  if (value == "morning-peak") return Scenario::MorningPeak;
  throw std::invalid_argument("scenario must be 'balanced' or 'morning-peak'");
}

}  // namespace neurogrid
