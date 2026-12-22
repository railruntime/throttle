# Handheld throttle roadmap

## Now

Exercise the shared protocol in memory on the host and build the simulation for ESP32-S3 and ESP32-C3. Keep board-specific wiring and physical outputs out of this phase.

Cross-compile the separate discovery image for each target. Keep discovery traffic isolated from movement authority.

## Next

Replay the protocol vectors on isolated boards when available. Verify discovery, echo reception, expiry and rediscovery with both serial logs. Review peer authentication, durable identity and counters before enabling a wireless control path. Measure loss and latency with no motors connected.

## Later

Review control layout, emergency stop access and stale feedback behavior before selecting a display, encoder, switches or battery.

[Current ecosystem priorities](https://github.com/railruntime/architecture/blob/main/ROADMAP.md)
