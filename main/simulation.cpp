// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"
#include "loopback.hpp"

namespace railruntime::throttle {

// Standalone case S5. A local Stop supersedes a pending simulated drive.
bool self_test() noexcept {
    using namespace control;
    using simulation::loopback;
    Throttle cab{"A", "77", 1, 10, 0};
    Decoder decoder{"77", 1, 10};
    constexpr Peer peer{"A", true, true};
    if (cab.display() != Display::inhibited || cab.drive(100, 0)) return false;

    const auto offer = loopback(decoder.authorize(peer, 0));
    if (!offer) return false;
    const auto claim = loopback(cab.claim(*offer, "77", 0));
    if (!claim) return false;
    const auto grant = loopback(decoder.receive(*claim, peer, 1));
    if (!grant || !cab.acknowledge(*grant, "77", 1)) return false;

    const auto drive = loopback(cab.drive(250, 2));
    if (!drive || cab.display() != Display::uncertain) return false;
    const auto delayed = loopback(decoder.receive(*drive, peer, 3, wire::Motion::stationary));
    if (!delayed || decoder.demand() != 250) return false;
    const auto stop = loopback(cab.stop(4));
    if (!stop || cab.heartbeat(4) || cab.acknowledge(*delayed, "77", 5)) return false;
    const auto stopped = loopback(decoder.receive(*stop, peer, 6));
    if (!stopped || !cab.acknowledge(*stopped, "77", 6)) return false;
    return cab.display() == Display::inhibited && !cab.acknowledged_demand() &&
           decoder.inhibited() && !decoder.demand() && !cab.drive(250, 7);
}

}  // namespace railruntime::throttle
