#include "neurogrid/neurogrid.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
int failures = 0;
void check(bool condition, const std::string& name) {
  if (!condition) { ++failures; std::cerr << "FAIL: " << name << '\n'; }
}
bool has_error(const neurogrid::ValidationResult& result, const std::string& message) {
  for (const auto& error : result.errors) if (error.find(message) != std::string::npos) return true;
  return false;
}
void resize_interval(neurogrid::Schedule& schedule, std::size_t index, neurogrid::Tick new_length) {
  const auto old_length = schedule.intervals[index].end - schedule.intervals[index].begin;
  const auto delta = new_length - old_length;
  schedule.intervals[index].end += delta;
  for (std::size_t i = index + 1; i < schedule.intervals.size(); ++i) {
    schedule.intervals[i].begin += delta;
    schedule.intervals[i].end += delta;
  }
}
template<class Fn> void throws(Fn fn, const std::string& name) {
  try { fn(); check(false, name); } catch (const std::exception&) { check(true, name); }
}
}

int main() {
  using namespace neurogrid;
  auto network = sample_network();
  const auto generated_a = grid_network(3, 3, 42);
  const auto generated_b = grid_network(3, 3, 42);
  check(generated_a.edge_count() == 24 &&
        shortest_path(generated_a, 0, 8).travel_time == shortest_path(generated_b, 0, 8).travel_time,
        "seeded grid network generation is deterministic");
  throws([&] { (void)grid_network(0, 3, 1); }, "invalid grid dimensions rejected");
  auto dijkstra = shortest_path(network, 0, 8);
  auto astar = shortest_path(network, 0, 8, RouteAlgorithm::AStar);
  check(dijkstra.found && dijkstra.travel_time == 20, "Dijkstra shortest distance");
  check(astar.found && astar.travel_time == dijkstra.travel_time, "A* agrees with Dijkstra");
  check(dijkstra.nodes == std::vector<int>({0, 1, 2, 5, 8}), "stable Dijkstra tie break");
  int reference[9][9]{};
  for (int i = 0; i < 9; ++i) for (int j = 0; j < 9; ++j) reference[i][j] = i == j ? 0 : 1000000;
  for (int from = 0; from < 9; ++from) for (const auto& edge : network.outgoing(from))
    reference[from][edge.to] = std::min(reference[from][edge.to], edge.travel_time + edge.signal_delay);
  for (int k = 0; k < 9; ++k) for (int i = 0; i < 9; ++i) for (int j = 0; j < 9; ++j)
    reference[i][j] = std::min(reference[i][j], reference[i][k] + reference[k][j]);
  check(dijkstra.travel_time == reference[0][8], "route agrees with independent Floyd-Warshall reference");
  check(shortest_path(network, 0, 8, RouteAlgorithm::Dijkstra, true).travel_time == 16,
        "emergency route uses priority delay weights");
  network.add_node({99, 99, 99});
  const auto unreachable = shortest_path(network, 0, 99);
  check(!unreachable.found, "missing endpoint rejected as no route");
  EdgeTimeProfiles profiles;
  profiles[{0, 1}] = {5, 5, 5};
  profiles[{1, 2}] = {1, 1, 1};
  const auto timed = time_dependent_path(network, profiles, 0, 2, 0, 30);
  check(timed.found && timed.travel_time == 6, "time dependent route uses departure profiles");
  profiles[{0, 1}] = {5, 1};
  throws([&] { (void)time_dependent_path(network, profiles, 0, 2, 0, 30); }, "non-FIFO profile rejected");
  profiles.clear();
  profiles[{0, 99}] = {1};
  throws([&] { (void)time_dependent_path(network, profiles, 0, 2, 0, 30); }, "profile for missing edge rejected");

  const auto intersection = four_way_intersection();
  QueueSnapshot queues;
  queues.upstream = {{0, 9}, {1, 2}, {2, 3}, {3, 1}};
  queues.downstream = {{0, 0}, {1, 0}, {2, 0}, {3, 0}};
  queues.downstream_free_slots = {{0, 10}, {1, 10}, {2, 10}, {3, 10}};
  queues.pedestrian_demand = {{7, 1}};
  const auto schedule = make_schedule(intersection, queues, Controller::MaxPressure, 10, 10, 100);
  const auto valid = validate_schedule(intersection, queues, schedule, 10);
  check(valid.valid, "generated schedule passes independent validator");
  auto expired = schedule;
  check(schedule.intervals.back().end <= schedule.expires_at, "schedule remains within certificate");
  check(!validate_schedule(intersection, queues, expired, schedule.expires_at + 1).valid,
        "expired certificate rejected");
  auto too_short = schedule;
  resize_interval(too_short, 0, 4);
  check(has_error(validate_schedule(intersection, queues, too_short, 10), "green duration"),
        "minimum green duration checked");
  auto too_long = schedule;
  resize_interval(too_long, 0, 31);
  check(has_error(validate_schedule(intersection, queues, too_long, 10), "green duration"),
        "maximum green duration checked");
  auto bad_red = schedule;
  const auto all_red = std::find_if(bad_red.intervals.begin(), bad_red.intervals.end(),
      [](const SignalInterval& interval) { return interval.aspect == Aspect::AllRed; });
  const auto red_index = static_cast<std::size_t>(std::distance(bad_red.intervals.begin(), all_red));
  resize_interval(bad_red, red_index, (all_red->end - all_red->begin) + 1);
  check(has_error(validate_schedule(intersection, queues, bad_red, 10), "all-red clearance"),
        "all-red duration checked");
  auto bad_pedestrian = schedule;
  const auto ped = std::find_if(bad_pedestrian.intervals.begin(), bad_pedestrian.intervals.end(),
      [](const SignalInterval& interval) { return interval.aspect == Aspect::PedestrianClearance; });
  const auto ped_index = static_cast<std::size_t>(std::distance(bad_pedestrian.intervals.begin(), ped));
  resize_interval(bad_pedestrian, ped_index, (ped->end - ped->begin) + 1);
  check(has_error(validate_schedule(intersection, queues, bad_pedestrian, 10), "pedestrian clearance"),
        "pedestrian clearance duration checked");
  auto broken = schedule;
  broken.intervals.erase(broken.intervals.begin() + 1);
  check(!validate_schedule(intersection, queues, broken, 10).valid, "missing yellow clearance rejected");
  auto blocked = queues;
  blocked.downstream_free_slots[0] = 0;
  check(!validate_schedule(intersection, blocked, schedule, 10).valid, "downstream storage violation rejected");
  QueueSnapshot emergency = queues;
  emergency.emergency_phase = 1;
  const auto emergency_schedule = make_schedule(intersection, emergency, Controller::MaxPressure, 0, 5, 100);
  check(validate_schedule(intersection, emergency, emergency_schedule, 0).valid &&
        emergency_schedule.intervals.front().phase_id == std::optional<int>(1), "emergency gets first green");
  auto restricted_intersection = intersection;
  restricted_intersection.allow_transition(1, 0);
  throws([&] { (void)make_schedule(restricted_intersection, queues, Controller::FixedTime, 0, 22, 100); },
         "schedule builder refuses an illegal phase transition");

  auto invalid_intersection = four_way_intersection();
  invalid_intersection.add_phase({2, {0, 1}, 1, 10, 2, 1, 1});
  Schedule conflict_schedule{0, 50, {{Aspect::Green, 2, 0, 2}, {Aspect::Yellow, 2, 2, 3},
      {Aspect::AllRed, std::nullopt, 3, 4}, {Aspect::Green, 0, 4, 19},
      {Aspect::Yellow, 0, 19, 22}, {Aspect::AllRed, std::nullopt, 22, 23}}, std::nullopt, 0};
  check(!validate_schedule(invalid_intersection, queues, conflict_schedule, 0).valid,
        "conflicting movements rejected by independent validator");
  throws([&] { (void)simulate(invalid_intersection, Controller::FixedTime, 10, 1); },
         "simulation refuses an internally conflicting phase");
  throws([&] { (void)make_schedule(invalid_intersection, queues, Controller::FixedTime, 0, 100, 500); },
         "schedule builder rejects output that fails independent conflict validation");

  const auto first = simulate(intersection, Controller::MaxPressure, 80, 42);
  const auto second = simulate(intersection, Controller::MaxPressure, 80, 42);
  check(first.phase_decisions == second.phase_decisions && first.arrivals == second.arrivals,
        "simulation deterministic for a fixed seed");
  const std::vector<int> pinned{1, 1, 1, 1, 1, -1, -1, -1, -1, 0,
                                0, 0, 0, 0, -1, -1, -1, -1, 1, 1};
  const auto regression = simulate(intersection, Controller::MaxPressure, 20, 42);
  check(regression.phase_decisions == pinned, "pinned deterministic controller decisions");
  check(first.served <= first.arrivals, "service count is bounded by generated demand");
  check(choose_phase(intersection, queues, Controller::MaxPressure, 0) == 0,
        "max pressure selects highest independent queue pressure");
  check(choose_phase(intersection, queues, Controller::FixedTime, 0) == 0,
        "fixed controller stable first phase");
  const auto peak_a = simulate(intersection, Controller::MaxPressure, 1000, 19, Scenario::MorningPeak);
  const auto peak_b = simulate(intersection, Controller::MaxPressure, 1000, 19, Scenario::MorningPeak);
  const auto balanced = simulate(intersection, Controller::MaxPressure, 1000, 19, Scenario::Balanced);
  check(peak_a.arrivals == peak_b.arrivals && peak_a.phase_decisions == peak_b.phase_decisions,
        "morning-peak scenario is reproducible");
  check(peak_a.arrivals != balanced.arrivals, "named demand scenarios generate distinct traffic");

  if (failures) return EXIT_FAILURE;
  std::cout << "all neurogrid tests passed\n";
  return EXIT_SUCCESS;
}
