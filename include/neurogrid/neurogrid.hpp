#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace neurogrid {

using Tick = std::int64_t;

struct Node { int id{}; int x{}; int y{}; };
struct Edge {
  int from{};
  int to{};
  int travel_time{1};
  int signal_delay{0};
  int emergency_delay{0};
};

class Network {
 public:
  void add_node(Node node);
  void add_edge(Edge edge);
  [[nodiscard]] bool has_node(int id) const noexcept;
  [[nodiscard]] const Node& node(int id) const;
  [[nodiscard]] const std::vector<Edge>& outgoing(int id) const;
  [[nodiscard]] const std::map<int, Node>& nodes() const noexcept { return nodes_; }
  [[nodiscard]] std::size_t edge_count() const noexcept { return edge_count_; }
 private:
  std::map<int, Node> nodes_;
  std::map<int, std::vector<Edge>> adjacency_;
  std::size_t edge_count_{0};
};

struct RouteResult {
  bool found{false};
  std::vector<int> nodes;
  Tick travel_time{0};
  std::size_t expanded{0};
};
enum class RouteAlgorithm { Dijkstra, AStar };
[[nodiscard]] RouteResult shortest_path(const Network& network, int start, int goal,
                                        RouteAlgorithm algorithm = RouteAlgorithm::Dijkstra,
                                        bool emergency = false);
using EdgeTimeProfiles = std::map<std::pair<int, int>, std::vector<int>>;
// Profiles are integer-tick travel durations. The FIFO condition is checked before search.
[[nodiscard]] RouteResult time_dependent_path(const Network& network,
                                               const EdgeTimeProfiles& profiles,
                                               int start, int goal, Tick departure,
                                               Tick horizon);

struct Movement { int id{}; int downstream_link{}; bool pedestrian{false}; };
struct Phase {
  int id{};
  std::vector<int> movements;
  int min_green{1};
  int max_green{1};
  int fixed_green{1};
  int yellow{1};
  int all_red{1};
};

class Intersection {
 public:
  void add_movement(Movement movement);
  void add_phase(Phase phase);
  void add_conflict(int first_movement, int second_movement);
  void allow_transition(int from_phase, int to_phase);
  void set_pedestrian_clearance(int ticks);
  [[nodiscard]] const std::map<int, Movement>& movements() const noexcept { return movements_; }
  [[nodiscard]] const std::map<int, Phase>& phases() const noexcept { return phases_; }
  [[nodiscard]] const Phase& phase(int id) const;
  [[nodiscard]] bool movements_conflict(int a, int b) const noexcept;
  [[nodiscard]] bool transition_allowed(int from, int to) const noexcept;
  [[nodiscard]] int pedestrian_clearance() const noexcept { return pedestrian_clearance_; }
 private:
  std::map<int, Movement> movements_;
  std::map<int, Phase> phases_;
  std::set<std::pair<int, int>> conflicts_;
  std::set<std::pair<int, int>> transitions_;
  int pedestrian_clearance_{0};
};

struct QueueSnapshot {
  std::map<int, int> upstream;
  std::map<int, int> downstream;
  std::map<int, int> downstream_free_slots;
  std::map<int, int> pedestrian_demand;
  std::optional<int> emergency_phase;
};
enum class Controller { FixedTime, MaxPressure };
enum class Scenario { Balanced, MorningPeak };
[[nodiscard]] int choose_phase(const Intersection& intersection,
                               const QueueSnapshot& queues, Controller controller,
                               Tick tick);

enum class Aspect { Green, Yellow, AllRed, PedestrianClearance };
struct SignalInterval {
  Aspect aspect{Aspect::AllRed};
  std::optional<int> phase_id;
  Tick begin{};
  Tick end{};
};
struct Schedule {
  Tick created_at{};
  Tick expires_at{};
  std::vector<SignalInterval> intervals;
  std::optional<int> emergency_phase;
  Tick emergency_deadline{};
};
[[nodiscard]] Schedule make_schedule(const Intersection& intersection,
                                     const QueueSnapshot& queues,
                                     Controller controller, Tick now,
                                     Tick green_horizon, Tick certificate_validity);
struct ValidationResult { bool valid{false}; std::vector<std::string> errors; };
// Intentionally validates the serialized schedule against the public intersection model.
[[nodiscard]] ValidationResult validate_schedule(const Intersection& intersection,
                                                  const QueueSnapshot& queues,
                                                  const Schedule& schedule,
                                                  Tick now);

struct SimulationResult {
  Tick ticks{};
  std::uint64_t seed{};
  Scenario scenario{Scenario::Balanced};
  std::uint64_t arrivals{};
  std::uint64_t served{};
  std::uint64_t queue_delay{};
  std::vector<int> phase_decisions;
  std::map<int, int> final_queues;
  [[nodiscard]] double mean_queue_delay() const noexcept;
};
[[nodiscard]] Intersection four_way_intersection();
[[nodiscard]] Network sample_network();
[[nodiscard]] Network grid_network(int rows, int columns, std::uint64_t seed);
[[nodiscard]] SimulationResult simulate(const Intersection& intersection,
                                        Controller controller, Tick ticks,
                                        std::uint64_t seed,
                                        Scenario scenario = Scenario::Balanced);
[[nodiscard]] std::string controller_name(Controller controller);
[[nodiscard]] Controller parse_controller(const std::string& value);
[[nodiscard]] std::string scenario_name(Scenario scenario);
[[nodiscard]] Scenario parse_scenario(const std::string& value);

}  // namespace neurogrid
