# Handheld throttle roadmap

## Now

Exercise the shared protocol in memory on the host and build the simulation for ESP32-S3 and ESP32-C3. Keep board-specific wiring and physical outputs out of this phase.

Cross-compile the separate discovery image for each target. Keep discovery traffic isolated from movement authority.

Pairing is a separate diagnostic image. Check wired approval, authenticated peer responses and local revocation without connecting the control state machine.

## Next

Replay the protocol vectors on isolated boards when available. Verify discovery, echo reception, expiry and rediscovery with both serial logs. Test persistence and interrupted enrollment. Review storage protection, per-command authentication and durable counters before enabling a wireless control path. Measure loss and latency with no motors connected.

## Later

Review control layout, emergency stop access and stale feedback behavior before selecting a display, encoder, switches or battery.

[Current ecosystem priorities](https://github.com/railruntime/architecture/blob/main/ROADMAP.md)
