#include "neurogrid/neurogrid.hpp"

#include <algorithm>
#include <stdexcept>

namespace neurogrid {
namespace {
class PortableRng {
 public:
  explicit PortableRng(std::uint64_t seed) : state_(seed + 0x9E3779B97F4A7C15ULL) {
    if (state_ == 0) state_ = 0x9E3779B97F4A7C15ULL;
  }
  std::uint32_t next() noexcept {
    state_ ^= state_ >> 12U; state_ ^= state_ << 25U; state_ ^= state_ >> 27U;
    return static_cast<std::uint32_t>((state_ * 0x2545F4914F6CDD1DULL) >> 32U);
  }
  std::uint32_t bounded(std::uint32_t bound) noexcept { return next() % bound; }
 private:
  std::uint64_t state_;
};
}

double SimulationResult::mean_queue_delay() const noexcept {
  return ticks == 0 ? 0.0 : static_cast<double>(queue_delay) / static_cast<double>(ticks);
}

SimulationResult simulate(const Intersection& intersection, Controller controller,
                          Tick ticks, std::uint64_t seed, Scenario scenario) {
  if (ticks < 0) throw std::invalid_argument("simulation ticks cannot be negative");
  if (scenario != Scenario::Balanced && scenario != Scenario::MorningPeak)
    throw std::invalid_argument("unknown simulation scenario");
  for (const auto& [phase_id, phase] : intersection.phases()) {
    (void)phase_id;
    for (std::size_t first = 0; first < phase.movements.size(); ++first) {
      for (std::size_t second = first + 1; second < phase.movements.size(); ++second) {
        if (intersection.movements_conflict(phase.movements[first], phase.movements[second]))
          throw std::invalid_argument("simulation phase contains conflicting movements");
      }
    }
  }
  SimulationResult result;
  result.ticks = ticks;
  result.seed = seed;
  result.scenario = scenario;
  for (const auto& [id, movement] : intersection.movements()) { (void)movement; result.final_queues[id] = 0; }
  PortableRng rng(seed);
  int active_phase = -1;
  int pending_phase = -1;
  int green_age = 0;
  int clearance_remaining = 0;
  for (Tick tick = 0; tick < ticks; ++tick) {
    for (const auto& [id, movement] : intersection.movements()) {
      (void)movement;
      bool arrives = false;
      if (scenario == Scenario::Balanced) {
        arrives = rng.bounded(4) == 0;
      } else {
        const Tick phase = tick % 1000;
        const bool peak = phase >= 300 && phase < 700;
        const std::uint32_t threshold = peak && (id == 0 || id == 2) ? 4U : 1U;
        arrives = rng.bounded(8) < threshold;
      }
      if (arrives) { ++result.final_queues[id]; ++result.arrivals; }
    }
    QueueSnapshot snapshot;
    snapshot.upstream = result.final_queues;
    for (const auto& [id, movement] : intersection.movements()) { (void)movement; snapshot.downstream[id] = 0; }
    int selected = choose_phase(intersection, snapshot, controller, tick);
    if (active_phase < 0) active_phase = selected;
    if (clearance_remaining > 0) {
      result.phase_decisions.push_back(-1);
      --clearance_remaining;
      if (clearance_remaining == 0) { active_phase = pending_phase; green_age = 0; }
    } else {
      if (selected != active_phase && !intersection.transition_allowed(active_phase, selected))
        selected = active_phase;
      const Phase& active = intersection.phase(active_phase);
      if (green_age >= active.max_green && selected == active_phase) {
        for (const auto& [id, unused] : intersection.phases()) {
          (void)unused;
          if (id != active_phase && intersection.transition_allowed(active_phase, id)) { selected = id; break; }
        }
        if (selected == active_phase)
          throw std::runtime_error("maximum green reached with no permitted successor phase");
      }
      if (selected != active_phase && green_age >= active.min_green) {
        pending_phase = selected;
        const int clearance = active.yellow + active.all_red;
        if (clearance > 0) {
          result.phase_decisions.push_back(-1);
          clearance_remaining = clearance - 1;
          if (clearance_remaining == 0) { active_phase = pending_phase; green_age = 0; }
        } else {
          active_phase = pending_phase;
          green_age = 0;
          result.phase_decisions.push_back(active_phase);
          for (const int movement : intersection.phase(active_phase).movements) {
            auto& queue = result.final_queues.at(movement);
            if (queue > 0) { --queue; ++result.served; }
          }
          ++green_age;
        }
      } else {
        result.phase_decisions.push_back(active_phase);
        for (const int movement : active.movements) {
          auto& queue = result.final_queues.at(movement);
          if (queue > 0) { --queue; ++result.served; }
        }
        ++green_age;
      }
    }
    for (const auto& [id, queue] : result.final_queues) { (void)id; result.queue_delay += static_cast<std::uint64_t>(queue); }
  }
  return result;
}

}  // namespace neurogrid
