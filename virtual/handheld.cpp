// SPDX-License-Identifier: GPL-3.0-only
#include "linked.hpp"
#include "operator_panel.hpp"
#include "profile_console.hpp"
#include "loopback.hpp"
#include <chrono>
#include <iostream>
#include <memory>

using namespace railruntime;
using namespace railruntime::throttle;

namespace {
constexpr control::Tick window = 30000;
constexpr control::Peer peer{"A", true, true};
constexpr control::FunctionProfile slots{0, 0, 1000, 0, 0, 0, 0, 0};

struct Bench {
    control::Throttle cab{"A", "77", 1, window, 0};
    control::Decoder decoder{"77", 1, window};
    OperatorPanel panel;
    bool reverse{};
    control::Tick last{};

    explicit Bench(InputProfile profile) : panel(cab, profile) {
        if (!decoder.configure(slots)) std::abort();
    }

    void sample(control::Tick now, Controls in) {
        decoder.advance(now);
        in.reverse = reverse;
        const auto motion = decoder.demand() ? wire::Motion::moving : wire::Motion::stationary;
        const auto offer = in.press && panel.menu().page == Menu::locomotive &&
            cab.display() == control::Display::inhibited ?
            simulation::loopback(decoder.authorize(peer, now)) : control::Outbound{};
        const auto packet = simulation::loopback(panel.poll(now, in,
            {motion, &slots, decoder.functions()}, offer, "77"));
        if (!packet) return;
        const auto reply = simulation::loopback(decoder.receive(*packet, peer, now, motion));
        if (reply && cab.acknowledge(*reply, "77", now)) last = now;
    }

    void report(control::Tick now, const Saved& saved) const {
        const auto& s = panel.screen();
        const auto& menu = panel.menu();
        const auto remaining = s.status == control::Display::accepted ?
            (window - (now - last) + 999) / 1000 : 0;
        std::cout << "{\"record\":\"" << encode(saved) << "\",\"status\":" << int(s.status)
                  << ",\"demand\":" << s.acknowledged << ",\"reverse\":" << reverse
                  << ",\"active\":" << int(decoder.functions()) << ",\"page\":" << menu.page
                  << ",\"cursor\":" << menu.cursor << ",\"step\":" << menu.step
                  << ",\"seconds\":" << remaining << "}" << std::endl;
    }
};
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--linked") return linked();
    using namespace std::chrono;
    const auto start = steady_clock::now();
    Saved saved{};
    auto bench = std::make_unique<Bench>(saved.profile);
    std::string line;
    while (std::getline(std::cin, line)) {
        const control::Tick now = duration_cast<milliseconds>(steady_clock::now()-start).count();
        Controls in{};
        if (line == "reverse") bench->reverse = !bench->reverse;
        else if (line == "press") in.press = true;
        else if (line == "menu") in.menu = true;
        else if (line == "stop") in.stop = true;
        else if (line == "left") in.keys[0] = true;
        else if (line == "right") in.keys[1] = true;
        else if (line == "lever") in.keys[2] = true;
        else if (line.compare(0, 5, "turn ") == 0) {
            auto r = std::from_chars(line.data()+5, line.data()+line.size(), in.turns);
            if (r.ec != std::errc{} || r.ptr != line.data()+line.size()) {
                std::cout << "null" << std::endl;
                continue;
            }
        } else if (line.compare(0, 6, "apply ") == 0) {
            Saved next{};
            if (!decode(std::string_view(line).substr(6), next) ||
                next.revision != saved.revision || saved.revision == 2147483647u ||
                !self_test(next.profile)) {
                std::cout << "null" << std::endl;
                continue;
            }
            saved = next;
            ++saved.revision;
            bench = std::make_unique<Bench>(saved.profile);
        } else if (line != "read") {
            std::cout << "null" << std::endl;
            continue;
        }
        bench->sample(now, in);
        // Each event represents a debounced gesture followed by its release.
        bench->sample(now, {});
        bench->report(now, saved);
    }
}
