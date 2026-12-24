// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"
#include "board.hpp"
#include "menu.hpp"
#include "loopback.hpp"

namespace railruntime::throttle {

namespace {
struct MemoryBoard final : Board {
    Inputs next{};
    Screen screen{};
    bool sample(Inputs& in) noexcept override {
        in = next;
        next = {};
        return true;
    }
    void render(const Screen& view) noexcept override { screen = view; }
};
}  // namespace

// Standalone case S5. A local Stop supersedes a pending simulated drive.
bool self_test() noexcept {
    using namespace control;
    using simulation::loopback;
    Throttle cab{"A", "77", 1, 10, 0};
    MemoryBoard board;
    Panel panel{board, cab};
    Decoder decoder{"77", 1, 10};
    constexpr Peer peer{"A", true, true};
    if (cab.display() != Display::inhibited || cab.drive(100, 0)) return false;

    const auto offer = loopback(decoder.authorize(peer, 0));
    if (!offer) return false;
    Menu menu;
    if (menu.select() != Menu::none || menu.page != Menu::home) return false;
    if (menu.select() != Menu::none || menu.page != Menu::locomotive) return false;
    board.next.claim = menu.select() == Menu::claim;
    const auto claim = loopback(panel.poll(0, offer, "77"));
    if (!claim) return false;
    const auto grant = loopback(decoder.receive(*claim, peer, 1));
    if (!grant || !cab.acknowledge(*grant, "77", 1)) return false;

    board.next.detents = 10;
    const auto drive = loopback(panel.poll(2));
    if (!drive || board.screen.status != Display::uncertain) return false;
    const auto delayed = loopback(decoder.receive(*drive, peer, 3, wire::Motion::stationary));
    if (!delayed || decoder.demand() != 250) return false;
    board.next.stop = true;
    const auto stop = loopback(panel.poll(4));
    if (!stop || cab.heartbeat(4) || cab.acknowledge(*delayed, "77", 5)) return false;
    const auto stopped = loopback(decoder.receive(*stop, peer, 6));
    if (!stopped || !cab.acknowledge(*stopped, "77", 6)) return false;
    return cab.display() == Display::inhibited && !cab.acknowledged_demand() &&
           decoder.inhibited() && !decoder.demand() && !cab.drive(250, 7);
}

}  // namespace railruntime::throttle
