#include "neurogrid/neurogrid.hpp"

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <stdexcept>

namespace py = pybind11;
namespace neurogrid {
namespace {
struct PyResult {
  SimulationResult value;
  [[nodiscard]] py::dict summary() const {
    py::dict out;
    out["ticks"] = value.ticks;
    out["seed"] = value.seed;
    out["scenario"] = scenario_name(value.scenario);
    out["arrivals"] = value.arrivals;
    out["served"] = value.served;
    out["queue_delay"] = value.queue_delay;
    out["mean_queue_delay"] = value.mean_queue_delay();
    out["final_queues"] = value.final_queues;
    return out;
  }
};
struct PySimulation {
  explicit PySimulation(Controller controller) : controller_(controller) {}
  [[nodiscard]] PyResult run(Tick steps, std::uint64_t seed, Scenario scenario) const {
    return {simulate(four_way_intersection(), controller_, steps, seed, scenario)};
  }
  Controller controller_;
};
}
}

PYBIND11_MODULE(_core, module) {
  module.doc() = "NEUROGRID C++20 traffic algorithms";
  py::enum_<neurogrid::RouteAlgorithm>(module, "RouteAlgorithm")
      .value("DIJKSTRA", neurogrid::RouteAlgorithm::Dijkstra)
      .value("ASTAR", neurogrid::RouteAlgorithm::AStar);
  py::class_<neurogrid::Network>(module, "Network")
      .def(py::init<>())
      .def("add_node", &neurogrid::Network::add_node)
      .def("add_edge", &neurogrid::Network::add_edge)
      .def_property_readonly("node_count", [](const neurogrid::Network& graph) { return graph.nodes().size(); })
      .def_property_readonly("edge_count", &neurogrid::Network::edge_count);
  py::class_<neurogrid::Node>(module, "Node")
      .def(py::init<int, int, int>())
      .def_readonly("id", &neurogrid::Node::id)
      .def_readonly("x", &neurogrid::Node::x)
      .def_readonly("y", &neurogrid::Node::y);
  py::class_<neurogrid::Edge>(module, "Edge")
      .def(py::init<int, int, int, int, int>(), py::arg("from"), py::arg("to"),
           py::arg("travel_time") = 1, py::arg("signal_delay") = 0,
           py::arg("emergency_delay") = 0);
  py::class_<neurogrid::RouteResult>(module, "RouteResult")
      .def_readonly("found", &neurogrid::RouteResult::found)
      .def_readonly("nodes", &neurogrid::RouteResult::nodes)
      .def_readonly("travel_time", &neurogrid::RouteResult::travel_time)
      .def_readonly("expanded", &neurogrid::RouteResult::expanded);
  module.def("plan_route", &neurogrid::shortest_path, py::arg("network"), py::arg("start"),
             py::arg("goal"), py::arg("algorithm") = neurogrid::RouteAlgorithm::Dijkstra,
             py::arg("emergency") = false);
  module.def("create_grid", &neurogrid::grid_network, py::arg("rows"),
             py::arg("columns"), py::arg("seed") = 42);
  py::enum_<neurogrid::Controller>(module, "ControllerKind")
      .value("FIXED_TIME", neurogrid::Controller::FixedTime)
      .value("MAX_PRESSURE", neurogrid::Controller::MaxPressure);
  py::enum_<neurogrid::Scenario>(module, "Scenario")
      .value("BALANCED", neurogrid::Scenario::Balanced)
      .value("MORNING_PEAK", neurogrid::Scenario::MorningPeak);
  py::class_<neurogrid::PyResult>(module, "SimulationResult")
      .def("summary", &neurogrid::PyResult::summary)
      .def_property_readonly("phase_decisions", [](const neurogrid::PyResult& result) {
        return result.value.phase_decisions;
      });
  py::class_<neurogrid::PySimulation>(module, "Simulation")
      .def(py::init<neurogrid::Controller>())
      .def("run", &neurogrid::PySimulation::run, py::arg("steps"), py::arg("seed") = 42,
           py::arg("scenario") = neurogrid::Scenario::Balanced);
}
