// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"
#include "operator_panel.hpp"
#include "loopback.hpp"

namespace railruntime::throttle {

// Standalone case S5. A local Stop supersedes a pending simulated drive.
bool self_test(InputProfile profile) noexcept {
    using namespace control;
    using simulation::loopback;
    Throttle cab{"A", "77", 1, 10, 0};
    OperatorPanel panel{cab, profile};
    Decoder decoder{"77", 1, 10};
    constexpr Peer peer{"A", true, true};
    if (cab.display() != Display::inhibited || cab.drive(100, 0)) return false;

    const auto offer = loopback(decoder.authorize(peer, 0));
    if (!offer) return false;
    Controls menu{}, press{};
    menu.menu = true;
    press.press = true;
    if (panel.poll(0, menu) || panel.poll(0, press) ||
        panel.menu().page != Menu::locomotive || panel.poll(0, {})) return false;
    const auto claim = loopback(panel.poll(0, press, {}, offer, "77"));
    if (!claim) return false;
    const auto grant = loopback(decoder.receive(*claim, peer, 1));
    if (!grant || !cab.acknowledge(*grant, "77", 1)) return false;

    const Observation idle{wire::Motion::stationary};
    if (panel.poll(1, {}, idle)) return false;
    Controls dial{};
    dial.turns = profile.invert_encoder ? -10 : 10;
    const auto drive = loopback(panel.poll(2, dial, idle));
    if (!drive || panel.screen().status != Display::uncertain) return false;
    const auto delayed = loopback(decoder.receive(*drive, peer, 3, wire::Motion::stationary));
    const auto expected = std::min(profile.limit, static_cast<int>(profile.step * 10));
    if (!delayed || decoder.demand() != expected) return false;
    Controls button{};
    button.stop = true;
    const auto stop = loopback(panel.poll(4, button));
    if (!stop || cab.heartbeat(4) || cab.acknowledge(*delayed, "77", 5)) return false;
    const auto stopped = loopback(decoder.receive(*stop, peer, 6));
    if (!stopped || !cab.acknowledge(*stopped, "77", 6)) return false;
    return cab.display() == Display::inhibited && !cab.acknowledged_demand() &&
           decoder.inhibited() && !decoder.demand() && !cab.drive(250, 7);
}

}  // namespace railruntime::throttle
