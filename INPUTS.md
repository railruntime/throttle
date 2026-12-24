# Configurable handheld controls

The default simulation uses [OperatorPanel](main/operator_panel.hpp) to translate gestures into the shared [panel interface](main/board.hpp). The existing diagnostic wireless console and desktop bench keep their own controls. There is no GPIO reader or automatic heartbeat in this prototype.

## Set up a handheld over USB

Use a fresh simulation build (main task stack 8192 bytes) and an isolated bench. In the server open **Devices → Handheld inputs**, choose **Read handheld** and select the primary UART console through a USB bridge. Opening the port may reset the board. Edit and choose **Save and verify**. **Use standard settings** fills the stock draft, even on a custom build.

The [v1 settings console](main/profile_console.hpp) runs after the startup simulation. Only use trusted USB hosts. The board identifier is a public base MAC and provides no authentication. The profile is one versioned NVS string in namespace `rr_panel`, key `inputs`. Missing data selects compiled defaults. Stored settings override them on subsequent boots. The simulation exercises each candidate before saving. A failed startup check blocks configuration. Inspect the primary console and preserve pairing data. Never erase shared flash as a routine fix.

Hardware checks remain open. Record the board ID and revision, save a distinctive demand limit, disconnect power, reboot and read again. Check for the same revision and limit and a passing startup simulation. Repeat on a sacrificial bench through interrupted writes and check for a complete old or new record or a reported storage failure. No physical input is sampled yet.

## Change the layout without forking

To change the fallback for an unconfigured board, edit the defaults in [input_profile.hpp](main/input_profile.hpp) and rebuild. For another panel in your own application, pass an InputProfile when constructing OperatorPanel. The panel copies it. Choose the profile before claiming control.

For example, to swap the first two keys, invert a backwards encoder, limit demand to 60% and require an extra click before reversing, replace the single declaration of `standard` with the following. Keep the existing static assertion.

```cpp
inline constexpr InputProfile standard = [] {
    InputProfile p{};
    p.invert_encoder = true;
    p.limit = 600;
    p.confirm_reversal = true;
    p.keys = {Binding::f1, Binding::f0, Binding::f2};
    return p;
}();
```

Run [the host check](README.md#build-and-test) with the pinned protocol checkout. For a diagnostic release, record the actual revision of any custom firmware. A published fork is optional. Larger changes such as a touch screen or custom input hardware can provide their own adapter.

| Setting | Default | Options |
| --- | --- | --- |
| dial | signed_speed | Clockwise increases signed demand. Use direction_switch for a separate maintained reverse level and a magnitude dial. |
| invert_encoder | false | Flip the detent sign, including menu scrolling. |
| step | 25 | 1–1000 thousandths per detent. Menu → Settings selects 25, 50 or 100 during the current session in memory. |
| limit | 1000 | 1–1000 thousandths in either direction. This is a local demand limit, not a speed measurement. |
| fast_multiplier | 1 | 1–4. Applies to batches of four or more detents increasing nonzero magnitude. Depends on sampling frequency. |
| confirm_reversal | false | Also require a distinct knob click at confirmed rest before reversing. |
| keys | F0, F1, F2 | Left, right and lever. Choose f0 through f7 or unused. Either key can instead request one explicit renewal with renew. |

## Operator behavior

- Turn from confirmed rest to request positive or negative demand. Turning through zero discards the excess. Wait for zero acknowledgement, a stationary observation and a quiet sample with the knob released. Turn again to request motion. Moving or unknown feedback blocks a start from zero. The decoder retains its independent direction checks.
- Press the dial to request zero while driving. If a command is still awaiting acknowledgement, a new press requests Stop instead. Stop and input failure always take priority. Neither is remappable. A Stop request alone cannot establish standstill.
- At zero use Menu, turn to navigate and press to select. Choose Locomotive and press with a fresh authenticated offer to claim the configured decoder. Menu goes back. No gesture automatically claims or renews control. Leaving a menu requires a fresh idle sample before driving.
- With the example locomotive profile the left and right keys toggle F0 and F1. The spring-return whistle lever requests one F2 pulse per pull. Holding it does not retrigger. The decoder sets pulse duration. The lever ignores latching slots. Disabled slots and missing function observations produce no function command.
- The menu can select other functions. Custom key assignments address logical slots, so configure slot behavior and output wiring separately on the locomotive. Avoid relying on fixed printed labels across different locomotive profiles.

## Adapter contract

Pass debounced levels and the signed detent count consumed since the previous poll through `Controls`. Sample the dedicated Stop independently of display work. Set `valid=false` on a read failure. The input adapter must provide current, authenticated observations for the correct locomotive and control session. Invalidate motion on loss, reset, ownership change or a zero request until new evidence establishes standstill. Omit the slot table if the profile or active mask is unknown. The simulation supplies these observations directly. It cannot establish physical braking or telemetry freshness.

A dial gesture wins over a simultaneous accessory press. Simultaneous accessory presses use left, right, lever order. Do not replay discarded input. The existing screen reports acknowledged demand and controller state. A board implementation should display uncertainty and faults separately from the last acknowledgement.

[Host tests](test/operator_panel.cpp) cover signed and switched control, extreme counts, reversal, missing observations, menu sensitivity, remapping, pulse expiry, pending commands, Stop precedence and explicit renewal.
