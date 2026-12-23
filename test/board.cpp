// SPDX-License-Identifier: GPL-3.0-only
#include "board.hpp"
#include <cassert>

using namespace railruntime;
using namespace railruntime::throttle;
namespace {
struct Fake final : Board {
    Inputs next{};
    Screen view{};
    bool ok{true};
    bool sample(Inputs& in) noexcept override {
        in = next;
        next = {};
        return ok;
    }
    void render(const Screen& s) noexcept override { view = s; }
};

struct Session {
    Fake board;
    control::Throttle cab{"A", "77", 1, 100, 0};
    Panel panel{board, cab, 50};
    control::Decoder decoder{"77", 1, 100};
    control::Peer peer{"A", true, true};

    Session() {
        auto offer = decoder.authorize(peer, 0);
        board.next.detents = 4;
        assert(!panel.poll(0, offer, "77"));
        board.next.claim = true;
        deliver(panel.poll(0, offer, "77"), 1);
        assert(!panel.poll(1) && board.view.status == control::Display::accepted);
    }
    void deliver(control::Outbound packet, control::Tick now) {
        assert(packet);
        auto reply = decoder.receive(*packet, peer, now, wire::Motion::stationary);
        assert(reply && cab.acknowledge(*reply, "77", now));
    }
};
}  // namespace

void check_board() {
    {
        Session s;
        s.board.next.detents = 32767;
        auto drive = s.panel.poll(2);
        assert(s.board.view.status == control::Display::uncertain && !s.board.view.acknowledged);
        s.board.next.detents = -1;
        assert(!s.panel.poll(3));
        s.deliver(drive, 4);
        assert(!s.panel.poll(5) && s.board.view.acknowledged == 1000);
        s.board.next.reverse = true;
        s.board.next.detents = 5;
        s.deliver(s.panel.poll(6), 7);
        assert(!s.decoder.demand());
        s.board.next.reverse = true;
        assert(!s.panel.poll(8) && s.board.view.reverse);
        s.board.next.reverse = true;
        s.board.next.detents = 2;
        s.deliver(s.panel.poll(9), 10);
        assert(s.decoder.demand() == -100);
        s.board.next.reverse = true;
        s.board.next.detents = -32768;
        s.deliver(s.panel.poll(11), 12);
        assert(!s.decoder.demand());
    }
    {
        Session s;
        s.board.next.function = Function{8, true};
        assert(!s.panel.poll(2));
        s.board.next.function = Function{3, true};
        s.deliver(s.panel.poll(3), 4);
        assert(s.decoder.functions() == 8);
        s.board.next.keep = true;
        s.deliver(s.panel.poll(5), 6);
        assert(!s.panel.poll(106));
        assert(s.board.view.status == control::Display::stale);
    }
    for (bool failure : {false, true}) {
        Session s;
        s.board.next.detents = 3;
        s.deliver(s.panel.poll(2), 3);
        s.board.ok = !failure;
        s.board.next.stop = !failure;
        s.board.next.detents = 3;
        s.board.next.keep = true;
        s.board.next.function = Function{1, true};
        auto stop = s.panel.poll(4);
        assert(s.board.view.input_fault == failure && s.board.view.stop == !failure);
        s.board.next.stop = !failure;
        assert(!s.panel.poll(5));
        s.deliver(stop, 6);
        assert(s.decoder.inhibited() && !s.decoder.demand() && !s.decoder.functions());
        s.board.ok = true;
        s.board.next.detents = 10;
        assert(!s.panel.poll(7));
        assert(s.board.view.status == control::Display::inhibited);
    }
}
