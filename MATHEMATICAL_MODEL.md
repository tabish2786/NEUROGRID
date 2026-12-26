# Mathematical model

## Routing

The network is a finite directed graph `G=(V,E)`. Each edge has positive integer travel time
`tau_e`, a nonnegative ordinary signal delay, and a nonnegative emergency signal delay. Ordinary
route weight is `tau_e + signal_delay`; emergency weight replaces that delay with
`emergency_delay`. Dijkstra and A* minimize the sum of edge weights.

For a time profile, edge arrival is `A_e(t)=t+d_e(t)`. FIFO means `A_e(t+1) >= A_e(t)`, which
supports earliest-arrival label setting. The implementation uses integer ticks and a finite input
profile followed by a constant tail.

## Queue model

Each movement has nonnegative integer upstream queue `q_up` and downstream queue `q_down`.
Max-Pressure phase score is `P(p)=sum_{m in p}(q_up(m)-q_down(m))`. One service unit is removed per
active movement per green tick. Phase changes consume configured yellow and all-red ticks,
represented by `-1` in the simulation decision trace.

The `balanced` scenario draws each movement's arrival with probability 1/4. `morning-peak` repeats
on a 1,000-tick period: during ticks 300–699, movements 0 and 2 draw with probability 1/2 and the
other movements with probability 1/8; outside that interval all movements draw with probability
1/8. Draws come from the fixed portable pseudo-random stream.

## Signal schedule

A schedule is a contiguous sequence of half-open intervals `[begin,end)`. A green interval names a
phase. It is followed by that phase's yellow and all-red durations, then pedestrian clearance when
pedestrian demand is present. Green is constrained by `[g_min,g_max]`; a queue cannot receive green
when its represented downstream link has zero free slots. A certificate is valid through
`expires_at` and the full schedule must end no later than that tick.

For the schedule builder's Max-Pressure timing, `g = clamp(g_fixed + floor(max(0,P)/2),
g_min,g_max)`. Simulation traces record active phase IDs on green ticks and `-1` on yellow/all-red
ticks.

This model does not represent amber driver behavior, clearance speed, pedestrian walking distance,
conflict areas, or regulatory timing standards. Those parameters require domain calibration before
any operational interpretation.
