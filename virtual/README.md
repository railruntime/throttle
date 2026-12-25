# Virtual handheld

Use Python 3.10+, a C++17 compiler and the [protocol checkout](../README.md#build-and-test). From the throttle root run `python3 -B virtual/app.py`. Open the printed loopback URL in a modern browser. One process represents one bench shared across tabs. Use Ctrl+C to exit. No database, board, USB access or internet connection is required.

1. Choose **Menu / Back** and press the dial twice to select locomotive 77 and take control.
2. Drag up or down, scroll over the knob or use the arrows. Shift with the arrows or plus/minus sends four detents together. Signed speed starts in either direction. Crossing zero discards overshoot. Each gesture includes a quiet release sample.
3. Try Light, Bell and the whistle. F2 pulses for one second. All other slots toggle. The lever only works with pulsed slots. The display shows acknowledged demand and active function bits.
4. Press the dial while moving for zero. At zero use Menu, turn to Functions, Status or Settings and press to select. Settings changes the current step until restart.
5. Stop or Escape releases control. After 30 seconds without a command, press Stop to clear expiry before selecting again. Display refreshes never renew control.
6. Edit the profile and choose **Apply and restart**. A new simulated cab and decoder start without authority. Defaults fills the form. Changes live in memory for this run and never write to a real handheld.

## Scope and checks

The local launcher builds a temporary native executable. The browser sends gestures to [OperatorPanel](../main/operator_panel.hpp). The firmware profile decoder and startup self-test validate changes. The shared throttle and decoder exchange encoded packets through an in-memory loopback. A monotonic clock advances on each sample, including display reads. Replies are immediate and zero demand implies simulated standstill. Real braking, authentication, input bounce, continuous rotation, packet loss, flash and radio timing remain outside this rehearsal.

Run `python3 -B test/virtual.py` for the native scenario. For the optional browser check start a fresh instance and run `node test/virtual.cjs http://127.0.0.1:PORT` using the printed address, Node with playwright-core available and Chrome at CHROME_BIN or /usr/bin/google-chrome. Allow at least 35 seconds for the idle test. This changes the simulated profile and resets it to defaults.

## Link to running locomotives

Use the updated protocol desktop bench checkout with [linked panel support](https://github.com/railruntime/protocol/blob/main/reference/bench/README.md#linked-virtual-handheld) for the simulators. The separate firmware protocol pin still builds the local mapper.

1. Run one keyed desktop simulator per locomotive with `--web-control`. Pair and bind each in the local server. Wait for confirmed settings.
2. In **Devices → Handheld**, choose individual locomotives and download **linked-handheld.json**. Use the file only on the trusted simulator computer.
3. Run `python3 -B virtual/app.py --fleet /path/to/linked-handheld.json`. Open the printed address. Choose a locomotive and use **Offer to handheld** then **Take control**. If a browser already controls it, request control and wait for approval instead.
4. Turn the dial. Press it to request zero. The linked decoder can coast. Wait for stationary feedback before offering to the browser or approving its request. The recipient must explicitly take control. **Renew control** extends the ten-second bench session once. Screen refreshes never renew it.
5. Stop and verify inhibition before changing locomotives or closing. Resolve pending transfers first. Stop can also interrupt a web owner. Use the original decoder console for local stop if the link or acknowledgement fails.

The same C++ gesture mapper drives both modes. Linked mode keeps the radio session on the existing bench, reads its function assignments and uses its motion feedback. Each simulator represents its own paired handheld peer. No credentials or database access are required by the panel. Input settings are local to this panel process. Use one operator per handheld. The lab is for individual simulations only.

Export again and restart the panel after changing bindings, installed profiles or simulator processes. Check current service status in the server before use. The export cannot enforce later service changes. If the selected bench is unavailable, verify it stopped before restarting the panel with a fresh file.
