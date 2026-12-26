# Algorithms

## Dijkstra

For a directed graph with nonnegative edge duration `w(u,v)`, maintain the smallest known `g(v)`
and expand the lexicographically smallest `(g,node_id)`. Complexity is `O((V+E) log V)` time and
`O(V+E)` storage. With positive edge weights it returns an exact shortest route. It does not model
turn restrictions or vehicle interactions.

## A*

The current heuristic uses the minimum observed travel-time / Manhattan-edge-distance ratio and
the Manhattan distance to the goal. This is a lower bound when node coordinates are in a consistent
metric and every edge duration respects those coordinates. Search uses stable `(f,g,node_id)` ties.
The heuristic may be zero on coordinate-degenerate graphs. Complexity is `O((V+E) log V)` in the
worst case. The API does not claim a speedup for every graph.

## Time-dependent earliest arrival

An edge can have a discrete duration profile indexed by departure tick; after the final profile
entry, the final duration is held constant. The engine rejects profiles that violate FIFO:
`t + d(t) <= t + 1 + d(t+1)`. Label-setting Dijkstra then minimizes arrival time. Under FIFO and
positive durations this is exact for the modeled profiles. The finite horizon can exclude a route.

## Seeded grid generation

The small network generator adds row-major nodes and bidirectional horizontal/vertical edges.
Edge durations are selected from `{1,2,3}` by the specified xorshift state transition. Generation
is `O(V+E)` time and storage and is exactly repeatable for a seed. It produces a synthetic grid,
not a calibrated road network.

## Fixed-time signal selection

Every 15 ticks the deterministic selector advances through eligible phase IDs in sorted order.
It is a baseline, not an optimized cycle plan. Blocked downstream links make a phase ineligible.

## Max-Pressure signal selection

For phase `p`, score `P(p) = sum_m (q_up(m) - q_down(m))` over its movements. Choose the largest
score; ascending phase ID breaks ties. A generated schedule sets
`g(p) = clamp(g_fixed + floor(max(0,P(p))/2), g_min, g_max)`. In the simulator, the chosen phase is
held for at least `g_min`, then transitions consume the active phase's yellow and all-red ticks;
the maximum green forces a permitted successor or the run reports that no safe successor exists.
This local heuristic has no global optimality guarantee and can starve low-pressure approaches.

## Scope and non-claims

PACE-MPC, actuated control, spillback-aware optimization, green-wave progression, and emergency
corridor scheduling are not implemented in this release slice. There are no results for them.

## Implemented API and engineering characteristics

| Method | Input / output | Time and memory | Guarantee and failure cases |
|---|---|---|---|
| Dijkstra | Network, start, goal, optional emergency delay mode → route, duration, expansion count | `O((V+E) log V)` time; `O(V)` search state, in addition to `O(V+E)` graph storage | Exact for the nonnegative integer edge costs. Unknown endpoint throws; disconnected goal returns `found=false`. |
| A* | Same route query, using integer coordinate lower bound → route and statistics | Worst case `O((V+E) log V)`; same `O(V)` search state | Exact when the coordinate heuristic is admissible. Degenerate coordinates reduce it to Dijkstra. |
| FIFO time-dependent Dijkstra | Network, edge duration profiles, departure, horizon → earliest-arrival route | `O((V+E) log V + S)`; `O(V+S)` where `S` is profile storage | Exact under FIFO and positive duration assumptions. Rejects non-FIFO profiles; finite horizon may hide later routes. |
| Fixed-time phase selection | Intersection, queues, tick → eligible phase ID | `O(P+M)` time, `O(P)` temporary eligible IDs | Deterministic cycle baseline. It can starve approaches when phase timing and demand do not align. |
| Max-Pressure selection | Same queue state → maximum pressure phase ID | `O(P+M)` time, `O(P)` eligible phase IDs | Exact argmax of the implemented score only; not a network-wide traffic optimum. Tie is ascending phase ID; downstream-full phases are skipped. |
| Schedule builder | Intersection, queue snapshot, policy, horizon, certificate lifetime → interval schedule | `O(M + P log P + K)` time, `O(K)` output, where `K` is interval count | Builds only this model's green/yellow/all-red/pedestrian sequence. Throws if all downstream links are blocked or certificate lifetime is too short. |
| Independent validator | Public intersection, snapshot, serialized schedule, current tick → all detected errors | `O(K + sum_p m_p^2)` time, `O(number of errors)` output | Checks modeled structural constraints, not physical-world safety or a cryptographic certificate. |
| Seeded simulator | Intersection, policy, ticks, seed → counters and per-tick phase trace (`-1` means clearance) | `O(T(P+M))` time, `O(T+M)` memory due to stored trace | Deterministic for this implementation. Synthetic arrivals and simplified service omit spillback propagation and vehicle dynamics. |

The checked benchmark includes 30 runs per signal policy and 1,000 ticks per run. On the local
Windows Release morning-peak baseline, fixed-time mean served was 798.73 with mean cumulative
queue-delay sum 37,545.63 and median runtime 372 µs. Max-Pressure measured 798.70 served, 6,607.73
queue-delay sum, and 395.5 µs. Raw records are in `benchmarks/baseline.csv` and
`benchmarks/baseline.json`. This small synthetic result is not evidence of a general policy
advantage.
