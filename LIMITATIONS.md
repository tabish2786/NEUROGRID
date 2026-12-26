# Limitations

- One abstract four-way intersection; no real road map import, lane geometry, turning movement
  calibration, vehicle dynamics, or adaptive arrival model.
- Integer tick model and simple service rule; no queue spillback propagation except a supplied
  free-slot gate in schedule validation.
- Max-Pressure uses a simplified movement queue differential and is not proven globally optimal.
- Emergency routing swaps a modeled signal-delay term; it does not coordinate a corridor or
  guarantee travel-time improvement.
- Schedule validation inspects the serialized schedule structure and configured metadata. It is
  not a certified traffic-safety proof or real signal controller.
- The benchmark's memory field is a result-container estimate, not process memory. Runtime results
  need Release builds and platform metadata.
- The browser page replays a saved trace only; live WASM execution, AI inference, and an operational dashboard are not implemented.
