# RailRuntime — Handheld throttle

Provide physical locomotive selection, speed, direction and emergency controls. Basic operation must work without a server. The decoder retains local fault handling.

## Status

Experimental ESP-IDF application. The ESP32-S3 is the provisional default and the ESP32-C3 is a second compile target. No particular board or pinout is required.

Try the [virtual handheld](virtual/README.md) with `python3 -B virtual/app.py`. Open the printed local URL to exercise the firmware controls without a board.
Connect it to the [running simulator fleet](virtual/README.md#link-to-running-locomotives) for web throttle handoffs.

Try the [configurable input profile](INPUTS.md) for signed rotary control, dial press, menu navigation, remappable function keys and a spring-return whistle lever. The default simulation exercises the profile without GPIO.

**Default simulation image.** On startup, the application runs one in-memory exchange and logs success or failure, then opens the idle [USB settings console](INPUTS.md) on success. The throttle requests simulated motion, then sends Stop before the drive acknowledgement arrives. The check verifies that the delayed reply cannot restore authority and that movement requires a fresh grant. No GPIO, physical feedback, motor driver or radio is configured by the application. The simulated control IDs, boot counter, feedback and clock ticks are synthetic and must stay isolated from real equipment.

[Component roadmap](ROADMAP.md) · [System proposal](https://github.com/railruntime/architecture/blob/main/SYSTEM_CONTEXT.md) · [Contributing](https://github.com/railruntime/.github/blob/main/CONTRIBUTING.md)

## Build and test

The shared C++ sources live in [railruntime/protocol](https://github.com/railruntime/protocol). Place that checkout beside this repository at the commit in [protocol.rev](protocol.rev). For another location, set `RAILRUNTIME_PROTOCOL` to an absolute checkout path. The scripts use the local files directly, so you can test protocol changes before updating the pin.

Run from this repository with a C++17 compiler. The host check uses the same simulation function as the device entry point.

```sh
test "$(git -C "${RAILRUNTIME_PROTOCOL:-../protocol}" rev-parse HEAD)" = "$(cat protocol.rev)"
test/host.sh
```

Activate ESP-IDF 6.1.1 with toolchains for your chosen targets. Build without flashing or connecting a board.

```sh
. "$IDF_PATH/export.sh"
test/build.sh esp32s3
test/build.sh esp32c3
```

Each target has its own configuration and artifacts under `build-<target>/`. The [CI workflow](.github/workflows/firmware.yml) checks out the pinned protocol commit, runs host tests and builds both targets. Publish the protocol revision before triggering remote builds. No binaries are distributed.

Local checks cover the host simulation and cross-compilation. Hardware boot, radio performance, timing and physical behavior remain untested.

## Optional ESP-NOW discovery image

This separate application transmits cleartext discovery beacons and echoes on channel 1 when run. It has no locomotive control code. Compile it with the same ESP-IDF environment as above.

```sh
test/build.sh esp32s3 discovery
test/build.sh esp32c3 discovery
```

Outputs live under `build-<target>-discovery/`. The bench defaults advertise `throttle-1` and look for `decoder-1`. For multiple sets, configure unique matching IDs in both images using the RailRuntime bench discovery menu. For example, after building the S3 image, run this from the repository root and rebuild.

```sh
idf.py -C discovery -B "$PWD/build-esp32s3-discovery" menuconfig
```

Registration is temporary and unauthenticated. A newer beacon refreshes the entry. Five seconds of silence removes it. An echo indicates a round trip only. Keep the bench isolated from motors and track power. Follow the [discovery checklist](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/DISCOVERY.md) when boards are available.

## Optional pairing diagnostic

Build a separate image for wired enrollment and encrypted ESP-NOW peer checks.

```sh
test/build.sh esp32s3 pairing
test/build.sh esp32c3 pairing
```

Outputs are in `build-<target>-pairing/`. Use the [pairing and revocation guide](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/PAIRING.md) from the pinned protocol checkout. This profile generates a persistent local identity and stores one peer record in NVS. It does not use the discovery labels or grant control. Local serial provisioning and flash storage are unencrypted. Use only on a trusted bench without motors. No physical pairing tests have been performed.

## Optional wireless simulation

Build with `test/build.sh esp32s3 wireless` or `test/build.sh esp32c3 wireless`. Outputs are in `build-<target>-wireless/`. Use the same paired boards and preserve their NVS storage. No keys are embedded in the image.

Wait for the decoder offer. Type `claim`, wait for acceptance, then try `drive 250`, `keep` and `stop`. A lost reply blocks ordinary requests. The ten-second manual supervision window is for testing only. Keep all motor hardware disconnected. Read the [wireless exercise and recovery checks](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/WIRELESS.md) before a bench trial.

The throttle verifies telemetry after an offer, rejects duplicate sequences and reports unknown after two seconds without a new sample. See the [desktop bench guide](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/reference/bench/README.md) for the dual-console setup.

## License

[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)

RailRuntime firmware and supporting code are licensed under [GNU GPL version 3 only](LICENSE) (`GPL-3.0-only`). No linking exception is granted. Review the exact SDK, radio libraries and corresponding source before distributing a binary. See the [firmware checklist](https://github.com/railruntime/architecture/blob/main/LICENSE_REVIEW.md#firmware-distribution).

General documentation, including this README, is [CC BY-SA 4.0](LICENSES/CC-BY-SA-4.0.txt). Third-party materials retain their own terms. See the [brand policy](https://github.com/railruntime/branding/blob/main/BRAND_USAGE.md) for names and marks.

## Identify installed firmware

On the pairing and wireless images, send `RR VERSION` at 115200 baud or use Devices → Firmware in the server. Compare the role, chip target, image type and both source revisions with the intended build. See the [version format](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/FIRMWARE.md).

**Storage change.** The previous protocol pin used a separate epoch and 103-byte record. This revision requires the combined 111-byte record. Older records block startup. Review [storage recovery](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/PAIRING.md#power-loss-and-recovery) before updating. Use fresh isolated test boards with matching images. There is no automatic migration or erase.

## Handheld board interface

The default simulation uses [OperatorPanel](main/operator_panel.hpp) with [Board and Panel](main/board.hpp) for sampled controls and display updates. A future adapter supplies debounced stop and reverse levels, signed encoder detents since the previous sample, single claim or keep events and explicit function requests for slots 0–7. The adapter must consume events once and avoid blocking the control loop. The screen reports the cab state, acknowledged target, selected direction, stop and input fault. An uncertain command is not confirmation of motion or standstill.

One detent changes magnitude by 25 thousandths by default. The step is configurable. Values saturate at zero and full demand. Changing direction while driving requests zero. A later detent after zero acknowledgement is required to reverse. The decoder still checks standstill. Inputs while awaiting acknowledgement are discarded except for Stop. An input read failure or asserted stop takes priority and requests one stop per hold. Release discards accumulated events. A lost request still depends on decoder-local supervision. Polling does not renew control.

The simulation uses an in-memory board only. GPIO assignments, electrical debouncing, encoder wiring, display refresh timing and physical emergency stop behavior remain unverified.

## Try the virtual handheld

From the pinned protocol checkout, run `python3 -B reference/bench/app.py` and select **Handheld**. The [desktop simulator](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/reference/bench/README.md#virtual-handheld) and the default firmware simulation both use [the same panel](https://github.com/railruntime/protocol/blob/9a32abb10a69b5286e2c36b5acc5b15136a8f65e/reference/cpp/handheld.hpp). The desktop menu supports paired decoder claims, function banks, status and speed step settings. The firmware self-test follows the same menu path to claim. Physical inputs and display drivers remain open.
