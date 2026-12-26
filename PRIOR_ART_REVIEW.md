# Prior-art review status

This is an initial engineering comparison, not a literature review or freedom-to-operate opinion.
The requested reference, [SwarmGrid](https://github.com/tabish2786/SwarmGrid), demonstrates a
modular C++ engine with separate headers, tests, deterministic decisions, headless benchmarks,
Python bindings, and a browser/WASM path. NEUROGRID uses those architecture practices as a quality
reference and does not reuse its source or warehouse algorithms.

Traffic methods such as Dijkstra/A*, fixed-time control, and Max-Pressure are established methods;
their presence alone is not presented as novel. Before claiming research contribution, compare
PACE-MPC or any future policy to published traffic control baselines, define the network/demand
model, disclose hyperparameters, and report raw repeated experiments with uncertainty. No patent
landscape search has been performed.
