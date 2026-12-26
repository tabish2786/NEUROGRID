import neurogrid as ng


def test_native_route_and_simulation():
    network = ng.create_grid(rows=3, columns=3, seed=42)
    assert network.node_count == 9
    assert network.edge_count == 24
    route = ng.plan_route(network, 0, 8, ng.RouteAlgorithm.ASTAR)
    assert route.found
    assert route.nodes[0] == 0 and route.nodes[-1] == 8
    result = ng.Simulation(ng.MaxPressureController()).run(steps=25, seed=7)
    summary = result.summary()
    assert summary["ticks"] == 25
    assert summary["served"] <= summary["arrivals"]
    peak = ng.Simulation(ng.FixedTimeController()).run(
        steps=1000, seed=7, scenario=ng.Scenario.MORNING_PEAK
    )
    assert peak.summary()["scenario"] == "morning-peak"
