#include "neurogrid/neurogrid.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <tuple>

namespace neurogrid {
namespace {
void validate_queues(const QueueSnapshot& queues) {
  const auto nonnegative = [](const auto& entries) {
    return std::all_of(entries.begin(), entries.end(), [](const auto& item) { return item.second >= 0; });
  };
  if (!nonnegative(queues.upstream) || !nonnegative(queues.downstream) ||
      !nonnegative(queues.downstream_free_slots) || !nonnegative(queues.pedestrian_demand))
    throw std::invalid_argument("queue and storage values must be nonnegative");
}
long long pressure(const Phase& phase, const QueueSnapshot& queues) {
  long long value = 0;
  for (const int movement : phase.movements) {
    const auto up = queues.upstream.find(movement);
    const auto down = queues.downstream.find(movement);
    if (up != queues.upstream.end()) value += up->second;
    if (down != queues.downstream.end()) value -= down->second;
  }
  return value;
}
bool has_pedestrian_demand(const QueueSnapshot& queues) {
  return std::any_of(queues.pedestrian_demand.begin(), queues.pedestrian_demand.end(),
                     [](const auto& item) { return item.second > 0; });
}
bool storage_available(const Intersection& intersection, const Phase& phase,
                       const QueueSnapshot& queues) {
  for (const int id : phase.movements) {
    const int link = intersection.movements().at(id).downstream_link;
    const auto it = queues.downstream_free_slots.find(link);
    if (it != queues.downstream_free_slots.end() && it->second <= 0) return false;
  }
  return true;
}
void append(Schedule& schedule, Aspect aspect, std::optional<int> phase, Tick length, Tick& cursor) {
  if (length <= 0) return;
  schedule.intervals.push_back({aspect, phase, cursor, cursor + length});
  cursor += length;
}
}

int choose_phase(const Intersection& intersection, const QueueSnapshot& queues,
                 Controller controller, Tick tick) {
  validate_queues(queues);
  if (tick < 0) throw std::invalid_argument("controller tick cannot be negative");
  if (intersection.phases().empty()) throw std::invalid_argument("intersection has no phases");
  if (queues.emergency_phase.has_value()) {
    const auto it = intersection.phases().find(*queues.emergency_phase);
    if (it == intersection.phases().end()) throw std::invalid_argument("unknown emergency phase");
    if (storage_available(intersection, it->second, queues)) return it->first;
    throw std::runtime_error("emergency phase is blocked by downstream storage");
  }
  std::vector<int> eligible;
  for (const auto& [id, phase] : intersection.phases()) {
    if (storage_available(intersection, phase, queues)) eligible.push_back(id);
  }
  if (eligible.empty()) throw std::runtime_error("all signal phases are blocked by downstream storage");
  if (controller == Controller::FixedTime) {
    const auto index = static_cast<std::size_t>((tick / 15) % static_cast<Tick>(eligible.size()));
    return eligible[index];
  }
  int chosen = eligible.front();
  long long best = std::numeric_limits<long long>::min();
  for (const int id : eligible) {
    const long long score = pressure(intersection.phase(id), queues);
    if (score > best) { best = score; chosen = id; }
  }
  return chosen;
}

Schedule make_schedule(const Intersection& intersection, const QueueSnapshot& queues,
                       Controller controller, Tick now, Tick green_horizon,
                       Tick certificate_validity) {
  validate_queues(queues);
  if (green_horizon <= 0 || certificate_validity <= 0)
    throw std::invalid_argument("schedule horizon and certificate validity must be positive");
  if (now < 0 || green_horizon > std::numeric_limits<Tick>::max() - now ||
      certificate_validity > std::numeric_limits<Tick>::max() - now)
    throw std::invalid_argument("schedule time range overflows");
  Schedule schedule{now, now + certificate_validity, {}, queues.emergency_phase, now + green_horizon};
  if (queues.emergency_phase && !intersection.phases().contains(*queues.emergency_phase))
    throw std::invalid_argument("unknown emergency phase");
  std::vector<int> order;
  std::map<int, long long> scores;
  for (const auto& [id, phase] : intersection.phases()) {
    if (storage_available(intersection, phase, queues)) {
      order.push_back(id);
      scores[id] = pressure(phase, queues);
    }
  }
  if (order.empty()) throw std::runtime_error("all signal phases are blocked by downstream storage");
  if (controller == Controller::MaxPressure) {
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
      return scores.at(a) > scores.at(b);
    });
  }
  if (queues.emergency_phase) {
    const auto it = std::find(order.begin(), order.end(), *queues.emergency_phase);
    if (it == order.end()) throw std::runtime_error("emergency phase is blocked by downstream storage");
    std::rotate(order.begin(), it, it + 1);
  } else if (controller == Controller::FixedTime && !order.empty()) {
    const auto offset = static_cast<std::size_t>((now / 15) % static_cast<Tick>(order.size()));
    std::rotate(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(offset), order.end());
  }
  Tick cursor = now;
  const Tick target = now + green_horizon;
  const bool pedestrians = has_pedestrian_demand(queues);
  std::size_t index = 0;
  std::optional<int> previous_phase;
  while (cursor < target) {
    std::size_t selected = index % order.size();
    if (previous_phase) {
      bool found = false;
      for (std::size_t offset = 0; offset < order.size(); ++offset) {
        const std::size_t candidate = (selected + offset) % order.size();
        if (order[candidate] != *previous_phase &&
            intersection.transition_allowed(*previous_phase, order[candidate])) {
          selected = candidate;
          found = true;
          break;
        }
      }
      if (!found) throw std::runtime_error("no legal phase transition can cover the requested horizon");
    }
    const Phase& phase = intersection.phase(order[selected]);
    int green = phase.fixed_green;
    if (controller == Controller::MaxPressure) {
      const long long candidate = static_cast<long long>(phase.fixed_green) + std::max(0LL, scores.at(phase.id)) / 2;
      green = static_cast<int>(std::min<long long>(phase.max_green, std::max<long long>(phase.min_green, candidate)));
    }
    append(schedule, Aspect::Green, phase.id, green, cursor);
    append(schedule, Aspect::Yellow, phase.id, phase.yellow, cursor);
    append(schedule, Aspect::AllRed, std::nullopt, phase.all_red, cursor);
    if (pedestrians) append(schedule, Aspect::PedestrianClearance, std::nullopt,
                            intersection.pedestrian_clearance(), cursor);
    previous_phase = phase.id;
    index = selected + 1;
    if (index > 100000) throw std::runtime_error("schedule exceeds phase-count safety limit");
  }
  if (cursor > schedule.expires_at) throw std::runtime_error("certificate validity is shorter than generated schedule");
  const ValidationResult checked = validate_schedule(intersection, queues, schedule, now);
  if (!checked.valid) {
    throw std::runtime_error("independent validator rejected generated schedule: " + checked.errors.front());
  }
  return schedule;
}

}  // namespace neurogrid
