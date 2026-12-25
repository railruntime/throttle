# Handheld throttle roadmap

## Now
Exercise [linked handheld transfers](virtual/README.md#link-to-running-locomotives) with individual locomotives. Group operation remains separate.

Rehearse profile changes, menu navigation and idle expiry with the [virtual handheld](virtual/README.md). Compare detent sampling and button feel on physical hardware when available.

Verify USB input settings on hardware across restart, interrupted writes and console reconnects. Check stack headroom before adding physical inputs.

Exercise [configurable gestures](INPUTS.md) in the default simulation. Verify signed zero crossing, optional direction switches, remapped keys and a pulse-only whistle lever.

The desktop roster bench exercises speed limits, per-unit calibration and momentum. On-device simulations retain direct response. Verify physical braking and standstill feedback separately.

The desktop bench now shares menu navigation and panel logic with the default firmware simulation. Compare physical inputs and OLED behavior when hardware arrives.

Run encoder, direction, stop, function and screen checks through the board-independent panel in the default simulation. Physical adapters remain open.

Exercise the shared protocol in memory on the host and build the simulation for ESP32-S3 and ESP32-C3. Keep board-specific wiring and physical outputs out of this phase.

Cross-compile the separate discovery image for each target. Keep discovery traffic isolated from movement authority.

Pairing is a separate diagnostic image. Check wired approval, authenticated peer responses and local revocation without connecting the control state machine.

The optional wireless simulation uses saved pairing data to authenticate control packets. The simulated demand stays in memory.

The wireless profile now supports authenticated telemetry and the desktop bench. Compare the two consoles during a simulated interruption.

## Next
Design a physical adapter with independent Stop sampling, fresh locomotive observations and explicit input fault handling. Review persistent user settings and supervision separately before wireless integration.


Compare installed pairing and wireless revisions with the build checkout before and after USB updates on isolated boards.

Replay the protocol vectors on isolated boards when available. Verify discovery, echo reception, expiry and rediscovery with both serial logs. Test persistence and interrupted enrollment. Review storage protection, per-command authentication and durable counters on isolated devices before considering any physical control path. Measure loss and latency with no motors connected.

## Later

Review control layout, emergency stop access and stale feedback behavior before selecting a display, encoder, switches or battery.

[Current ecosystem priorities](https://github.com/railruntime/architecture/blob/main/ROADMAP.md)
