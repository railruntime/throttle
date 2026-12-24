// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "simulation.hpp"
#include <charconv>
#include <cstdio>
#include <string>
#include <string_view>

namespace railruntime::throttle {

struct Saved {
    unsigned revision{};
    InputProfile profile{standard};
};

// Persist a versioned line, never the compiler's struct layout.
inline std::string encode(const Saved& s) {
    char line[96];
    const auto& p = s.profile;
    std::snprintf(line, sizeof line, "1 %u %d %d %u %d %u %d %d %d %d", s.revision,
        int(p.dial), int(p.invert_encoder), p.step, p.limit, p.fast_multiplier,
        int(p.confirm_reversal), int(p.keys[0]), int(p.keys[1]), int(p.keys[2]));
    return line;
}

inline bool decode(std::string_view line, Saved& saved) {
    // Bounds before narrowing or conversion to bool.
    int v[11]{};
    const char* next = line.data();
    const auto end = next + line.size();
    for (int i = 0; i < 11; ++i) {
        if (i && (next == end || *next++ != ' ')) return false;
        const auto parsed = std::from_chars(next, end, v[i]);
        if (parsed.ec != std::errc{}) return false;
        next = parsed.ptr;
    }
    if (next != end || v[0] != 1 || v[1] < 0 || (v[3] != 0 && v[3] != 1) ||
        (v[7] != 0 && v[7] != 1)) return false;
    Saved candidate{unsigned(v[1]), {Dial(v[2]), bool(v[3]), unsigned(v[4]), v[5],
        unsigned(v[6]), bool(v[7]), {Binding(v[8]), Binding(v[9]), Binding(v[10])}}};
    if (!candidate.profile.valid() || encode(candidate) != line) return false;
    saved = candidate;
    return true;
}

// The only writer is the idle USB task. A read failure never selects defaults.
template<class Store>
std::string profile_command(Store& store, const std::string& id, std::string_view line) {
    constexpr std::string_view prefix = "RR INPUT ";
    if (line.substr(0, prefix.size()) != prefix) return {};
    line.remove_prefix(prefix.size());
    const auto token = line.substr(0, 8);
    if (line.size() < 12 || line[8] != ' ' ||
        token.find_first_not_of("0123456789abcdef") != std::string_view::npos) return {};
    const auto reply = std::string("RR HANDHELD ") + std::string(token) + " " + id + " ";
    line.remove_prefix(9);
    Saved current;
    if (!store.load(current)) return reply + "ERROR STORAGE";
    if (line == "GET") return reply + encode(current);
    if (line.substr(0, 4) != "SET ") return reply + "ERROR FORMAT";
    line.remove_prefix(4);
    if (line.substr(0, id.size()+1) != id + " ") return reply + "ERROR DEVICE";
    line.remove_prefix(id.size()+1);
    Saved next;
    if (!decode(line, next)) return reply + "ERROR PROFILE";
    if (current.revision != next.revision) return reply + "ERROR STALE";
    if (encode(current) == encode(next)) return reply + encode(current);
    if (next.revision == 2147483647u) return reply + "ERROR FULL";
    if (!self_test(next.profile)) return reply + "ERROR TEST";
    ++next.revision;
    if (!store.save(next) || !store.load(current) || encode(current) != encode(next))
        return reply + "ERROR STORAGE";
    return reply + encode(current);
}

} // namespace railruntime::throttle
