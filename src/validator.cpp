#include "neurogrid/neurogrid.hpp"

#include <algorithm>
#include <exception>

namespace neurogrid {
namespace {
bool pedestrian_active(const QueueSnapshot& queues) {
  for (const auto& entry : queues.pedestrian_demand) if (entry.second > 0) return true;
  return false;
}

bool nonnegative_values(const std::map<int, int>& values) {
  for (const auto& entry : values) if (entry.second < 0) return false;
  return true;
}

bool phase_has_storage(const Intersection& intersection, const Phase& phase,
                       const QueueSnapshot& queues) {
  // Deliberately recomputed here from the public phase/movement model rather than
  // sharing the scheduler's phase eligibility helper.
  for (const int movement_id : phase.movements) {
    const auto movement = intersection.movements().find(movement_id);
    if (movement == intersection.movements().end()) return false;
    const auto available = queues.downstream_free_slots.find(movement->second.downstream_link);
    if (available != queues.downstream_free_slots.end() && available->second < 1) return false;
  }
  return true;
}
}

ValidationResult validate_schedule(const Intersection& intersection,
                                   const QueueSnapshot& queues,
                                   const Schedule& schedule, Tick now) {
  ValidationResult result{true, {}};
  const auto reject = [&](const char* message) {
    result.valid = false;
    result.errors.emplace_back(message);
  };
  if (!nonnegative_values(queues.upstream) || !nonnegative_values(queues.downstream) ||
      !nonnegative_values(queues.downstream_free_slots) ||
      !nonnegative_values(queues.pedestrian_demand))
    reject("queue and storage values must be nonnegative");
  if (now < 0 || schedule.created_at < 0 || schedule.expires_at < schedule.created_at)
    reject("certificate time range is invalid");
  if (schedule.intervals.empty()) reject("schedule has no intervals");
  else if (schedule.intervals.front().aspect != Aspect::Green)
    reject("schedule must begin with a green interval");
  if (schedule.created_at > now) reject("schedule was issued in the future");
  if (now > schedule.expires_at) reject("schedule certificate has expired");

  Tick cursor = schedule.created_at;
  for (const auto& interval : schedule.intervals) {
    if (interval.begin < 0 || interval.end < 0) reject("schedule interval time is negative");
    if (interval.begin != cursor) reject("schedule intervals are not contiguous");
    if (interval.end <= interval.begin) reject("schedule contains an empty or reversed interval");
    cursor = interval.end;
    const bool phase_required = interval.aspect == Aspect::Green || interval.aspect == Aspect::Yellow;
    if (phase_required != interval.phase_id.has_value()) reject("signal aspect has inconsistent phase id");
    if (interval.phase_id && !intersection.phases().contains(*interval.phase_id))
      reject("schedule references unknown phase");
  }
  if (cursor > schedule.expires_at) reject("schedule runs past certificate expiration");
  if (schedule.emergency_phase) {
    if (!intersection.phases().contains(*schedule.emergency_phase))
      reject("emergency certificate references unknown phase");
    if (schedule.emergency_deadline < schedule.created_at || schedule.emergency_deadline > schedule.expires_at)
      reject("emergency deadline is outside the certificate lifetime");
  }
  if (schedule.emergency_phase != queues.emergency_phase)
    reject("emergency request and schedule certificate do not match");

  std::optional<int> previous_green;
  for (std::size_t i = 0; i < schedule.intervals.size(); ++i) {
    const SignalInterval& green = schedule.intervals[i];
    if (green.aspect != Aspect::Green || !green.phase_id ||
        !intersection.phases().contains(*green.phase_id)) continue;
    const Phase& phase = intersection.phases().at(*green.phase_id);
    const Tick green_ticks = green.end - green.begin;
    if (green_ticks < phase.min_green || green_ticks > phase.max_green)
      reject("green duration violates phase minimum or maximum");
    if (!phase_has_storage(intersection, phase, queues))
      reject("green serves a movement with no downstream storage");
    for (std::size_t a = 0; a < phase.movements.size(); ++a) {
      for (std::size_t b = a + 1; b < phase.movements.size(); ++b) {
        if (intersection.movements_conflict(phase.movements[a], phase.movements[b]))
          reject("phase contains conflicting traffic movements");
      }
    }
    if (previous_green && *previous_green != phase.id &&
        !intersection.transition_allowed(*previous_green, phase.id))
      reject("phase transition is not permitted");

    std::size_t next = i + 1;
    const auto require_clearance = [&](Aspect aspect, Tick duration, const char* message) {
      if (duration == 0) return;
      if (next >= schedule.intervals.size() || schedule.intervals[next].aspect != aspect) {
        reject(message);
        return;
      }
      const SignalInterval& clearance = schedule.intervals[next];
      if (clearance.end - clearance.begin != duration) reject(message);
      if (aspect == Aspect::Yellow) {
        if (clearance.phase_id != phase.id) reject("yellow clearance names the wrong phase");
      } else if (clearance.phase_id) {
        reject("clearance interval unexpectedly names a phase");
      }
      ++next;
    };
    require_clearance(Aspect::Yellow, phase.yellow, "yellow clearance duration or order is incorrect");
    require_clearance(Aspect::AllRed, phase.all_red, "all-red clearance duration or order is incorrect");
    require_clearance(Aspect::PedestrianClearance,
                      pedestrian_active(queues) ? intersection.pedestrian_clearance() : 0,
                      "pedestrian clearance duration or order is incorrect");
    if (next < schedule.intervals.size() && schedule.intervals[next].aspect != Aspect::Green)
      reject("unexpected interval between phase greens");
    previous_green = phase.id;
  }

  if (schedule.emergency_phase) {
    const auto first_green = std::find_if(schedule.intervals.begin(), schedule.intervals.end(),
      [](const SignalInterval& interval) { return interval.aspect == Aspect::Green; });
    if (first_green == schedule.intervals.end() || first_green->phase_id != schedule.emergency_phase)
      reject("emergency phase is not the first green");
    else if (first_green->begin > schedule.emergency_deadline)
      reject("emergency phase misses its clearance deadline");
  }
  return result;
}

}  // namespace neurogrid
