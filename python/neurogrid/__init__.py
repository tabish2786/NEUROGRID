"""Python API for the NEUROGRID C++20 traffic engine."""

from ._core import (
    ControllerKind,
    Edge,
    Network,
    Node,
    RouteAlgorithm,
    Scenario,
    Simulation,
    SimulationResult,
    create_grid,
    plan_route,
    Simulation as _Simulation,
)


class FixedTimeController:
    """Fixed-duration, deterministic phase cycling."""

    kind = ControllerKind.FIXED_TIME


class MaxPressureController:
    """Select the compatible phase with the greatest queue pressure."""

    kind = ControllerKind.MAX_PRESSURE


class Simulation:
    """Run the currently supported single four-way intersection model."""

    def __init__(self, controller):
        self._simulation = _Simulation(controller.kind)

    def run(self, steps, seed=42, scenario=Scenario.BALANCED):
        return self._simulation.run(steps, seed, scenario)

__all__ = [
    "ControllerKind", "Edge", "FixedTimeController", "MaxPressureController",
    "Network", "Node", "RouteAlgorithm", "Scenario", "Simulation", "SimulationResult",
    "create_grid", "plan_route",
]
__version__ = "0.1.0"
