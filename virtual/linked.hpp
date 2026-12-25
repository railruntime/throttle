// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "operator_panel.hpp"
#include "profile_console.hpp"
#include <iostream>
#include <memory>
#include <sstream>

namespace railruntime::throttle {

// The linked cab lives on the bench. Only its gesture state belongs here.
inline int linked() {
    Saved saved{};
    auto mapper = std::make_unique<GestureMapper>(saved.profile);
    bool reverse{};
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream stream(line);
        int accepted{}, demand{}, motion{}, mask{};
        control::FunctionProfile slots{};
        if (!(stream >> accepted >> demand >> motion >> mask)) return 1;
        for (int& duration : slots) if (!(stream >> duration)) return 1;
        std::string cmd;
        if (!std::getline(stream >> std::ws, cmd)) return 1;
        Controls in{};
        if (cmd.compare(0, 6, "apply ") == 0) {
            Saved next{};
            if (!decode(std::string_view(cmd).substr(6), next) ||
                next.revision != saved.revision || saved.revision == 2147483647u ||
                !self_test(next.profile)) {
                std::cout << "null" << std::endl;
                continue;
            }
            saved = next;
            ++saved.revision;
            cmd = "reset";
        }
        if (cmd == "reset") {
            mapper = std::make_unique<GestureMapper>(saved.profile);
            reverse = false;
        } else if (cmd == "reverse" && saved.profile.dial == Dial::direction_switch) reverse = !reverse;
        else if (cmd == "press") in.press = true;
        else if (cmd == "menu") in.menu = true;
        else if (cmd == "left") in.keys[0] = true;
        else if (cmd == "right") in.keys[1] = true;
        else if (cmd == "lever") in.keys[2] = true;
        else if (cmd.compare(0, 5, "turn ") == 0) {
            const auto r = std::from_chars(cmd.data()+5, cmd.data()+cmd.size(), in.turns);
            if (r.ec != std::errc{} || r.ptr != cmd.data()+cmd.size()) {
                std::cout << "null" << std::endl;
                continue;
            }
        }
        in.reverse = reverse;
        Observation obs{wire::Motion(motion), mask < 0 ? nullptr : &slots, std::uint8_t(mask)};
        const auto status = accepted ? control::Display::accepted : control::Display::inhibited;
        Inputs event{}, idle{};
        mapper->translate(event, in, obs, status, demand);
        Controls release{};
        release.reverse = reverse;
        mapper->translate(idle, release, obs, status, demand);
        const auto& menu = mapper->menu();
        std::cout << "{\"record\":\"" << encode(saved) << "\",\"reverse\":" << reverse
                  << ",\"page\":" << menu.page << ",\"cursor\":" << menu.cursor
                  << ",\"step\":" << menu.step << ",\"command\":\"";
        if (event.claim && !accepted) std::cout << "claim";
        else if (event.keep) std::cout << "keep";
        else if (event.function) std::cout << "fn " << event.function->slot << " " << event.function->on;
        else if (event.detents || (accepted && demand && cmd == "reverse" && (demand < 0) != reverse))
            std::cout << "dial " << event.detents << " " << event.reverse << " " << saved.profile.limit;
        std::cout << "\"}" << std::endl;
    }
    return 0;
}
}  // namespace railruntime::throttle
