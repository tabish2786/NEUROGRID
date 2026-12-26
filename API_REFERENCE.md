# API reference

The public C++ declarations are in `include/neurogrid/neurogrid.hpp`.

| API | Purpose |
|---|---|
| `Network::add_node`, `add_edge` | Build a deterministic directed graph; invalid endpoints and weights throw. |
| `grid_network` | Generate a seeded rectangular grid for native, Python, and CLI use. |
| `shortest_path` | Dijkstra or A* with optional emergency delay weights. |
| `time_dependent_path` | FIFO profile route with departure and horizon. |
| `Intersection`, `QueueSnapshot` | Define movements, phases, conflicts, and queue/storage state. |
| `choose_phase` | Fixed-time or Max-Pressure decision for one tick. |
| `make_schedule` | Emit intervals and expiry metadata. |
| `validate_schedule` | Independently inspect intervals and return all detected errors. |
| `simulate` | Seeded intersection run with decision trace and queue summary. |

The Python surface exports `create_grid`, `plan_route`, `FixedTimeController`,
`MaxPressureController`, `Scenario`, `Simulation`, and `SimulationResult.summary()`. Python exceptions map to
standard Python exceptions through pybind11. C++ invalid inputs throw `std::invalid_argument` or
`std::out_of_range`.
