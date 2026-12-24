// SPDX-License-Identifier: GPL-3.0-only
#include "operator_panel.hpp"
#include <cassert>

using namespace railruntime;
using namespace railruntime::throttle;

namespace {
struct Trial {
    control::Throttle cab{"A", "77", 1, 5000, 0};
    control::Decoder decoder{"77", 1, 5000};
    control::Peer peer{"A", true, true};
    control::FunctionProfile slots{0, 0, 1000, 0, 0, 0, 0, -1};
    OperatorPanel panel;
    control::Tick tick{};
    wire::Motion motion{wire::Motion::stationary};

    explicit Trial(InputProfile profile = {}) : panel(cab, profile) {
        assert(decoder.configure(slots));
        Controls menu{}, click{};
        menu.menu = click.press = true;
        assert(!poll(menu) && !poll(click) && !poll(click));
        assert(panel.menu().page == Menu::locomotive);
        assert(!poll({}));
        auto offer = decoder.authorize(peer, tick);
        deliver(panel.poll(++tick, click, {}, offer, "77"));
        assert(!poll({}) && panel.screen().status == control::Display::accepted);
    }
    control::Outbound poll(Controls in) {
        return panel.poll(++tick, in, {motion, &slots, decoder.functions()});
    }
    void deliver(control::Outbound out) {
        assert(out);
        auto reply = decoder.receive(*out, peer, ++tick, motion);
        assert(reply && cab.acknowledge(*reply, "77", tick));
    }
    void turn(std::int16_t turns, int expected) {
        deliver(poll({turns}));
        assert(decoder.demand() == expected);
    }
};
}

void check_operator_panel() {
    Controls press{}, left{}, right{}, whistle{}, menu{};
    press.press = left.keys[0] = right.keys[1] = whistle.keys[2] = menu.menu = true;
    {
        Trial t;
        t.turn(4, 100);
        t.turn(-100, 0);
        // Overshoot, continuous rotation and missing standstill never reverse.
        assert(!t.poll({-1}));
        t.motion = wire::Motion::moving;
        assert(!t.poll({}) && !t.poll({-1}));
        t.motion = wire::Motion::unknown;
        assert(!t.poll({}) && !t.poll({-1}));
        t.motion = wire::Motion::stationary;
        assert(!t.poll({-1}) && !t.poll({}));
        t.turn(-1, -25);
        t.turn(-2, -75);
        t.turn(1, -50);
        t.deliver(t.poll(press));
        assert(!t.decoder.demand() && !t.decoder.inhibited());
        assert(!t.poll({}));
        t.turn(1, 25);
        auto pending = t.poll({1});
        assert(pending && !t.poll({-3}));
        t.deliver(t.poll(press));
        assert(t.decoder.inhibited());
    }
    {
        InputProfile p;
        p.invert_encoder = p.confirm_reversal = true;
        p.fast_multiplier = 2;
        p.step = 50;
        p.limit = 600;
        Trial t{p};
        t.turn(-1, 50);
        t.turn(-4, 450);
        t.turn(-32768, 600);
        t.turn(32767, 0);
        assert(!t.poll({}) && !t.poll({2}));
        assert(!t.poll(press) && !t.poll({}));
        t.turn(2, -100);
    }
    {
        InputProfile p;
        p.dial = Dial::direction_switch;
        Trial t{p};
        t.turn(2, 50);
        Controls reverse{};
        reverse.reverse = true;
        t.deliver(t.poll(reverse));
        assert(t.decoder.demand() == 0 && !t.poll(reverse));
        reverse.turns = 2;
        t.deliver(t.poll(reverse));
        assert(t.decoder.demand() == -50);
    }
    {
        Trial t;
        t.deliver(t.poll(left));
        assert(t.decoder.functions() == 1 && !t.poll(left));
        t.deliver(t.poll(right));
        assert(t.decoder.functions() == 3);
        t.deliver(t.poll(whistle));
        assert(t.decoder.functions() == 7);
        t.decoder.advance(t.tick += 1001);
        assert(t.decoder.functions() == 3 && !t.poll(whistle));
        t.deliver(t.poll(left));
        assert(t.decoder.functions() == 2);
        Controls stop = right;
        stop.stop = true;
        stop.turns = 10;
        t.deliver(t.poll(stop));
        assert(t.decoder.inhibited() && !t.decoder.functions() && !t.poll(stop));
        assert(!t.poll({7}));
    }
    {
        InputProfile p;
        p.keys = {Binding::f4, Binding::unused, Binding::f1};
        Trial t{p};
        assert(!t.poll(right) && !t.poll(whistle)); // Lever cannot latch F1.
        t.deliver(t.poll(left));
        assert(t.decoder.functions() == 16);
        assert(!t.poll({}) && !t.panel.poll(++t.tick, left)); // Missing function state.
        Controls fault{2};
        fault.valid = false;
        t.deliver(t.poll(fault));
        assert(t.decoder.inhibited() && t.panel.screen().input_fault);
    }
    {
        Trial t;
        assert(!t.poll(menu) && !t.poll({3}) && !t.poll(press));
        assert(t.panel.menu().page == Menu::settings);
        assert(!t.poll({1}) && !t.poll(press) && !t.poll(menu));
        assert(t.panel.menu().page == Menu::drive && !t.poll({}));
        t.turn(2, 100);
    }
    {
        InputProfile p;
        p.keys[0] = Binding::renew;
        Trial t{p};
        t.deliver(t.poll(left));
        assert(!t.poll(left));
        t.tick += 5000;
        assert(!t.poll(left) && t.panel.screen().status == control::Display::stale);
        p.keys[2] = Binding::renew;
        assert(!p.valid());
    }
}
