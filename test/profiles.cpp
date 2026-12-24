// SPDX-License-Identifier: GPL-3.0-only
#include "profile_console.hpp"
#include <cassert>

using namespace railruntime::throttle;

struct Memory {
    std::string data;
    int writes{};
    bool reject{}, drop{};
    bool load(Saved& s) {
        if (!data.empty()) return decode(data, s);
        s = {};
        return true;
    }
    bool save(const Saved& s) {
        ++writes;
        if (reject) return false;
        if (!drop) data = encode(s);
        return true;
    }
};

void check_profiles() {
    Memory m{};
    const std::string reply = "RR HANDHELD 123456ab 001122334455 ";
    auto query = [&](std::string command, std::string expected) {
        assert(profile_command(m, "001122334455", "RR INPUT 123456ab " + command) == reply + expected);
    };
    const std::string set = "SET 001122334455 1 ";
    const std::string fields = " 1 1 50 600 4 1 8 -1 7";
    query("GET", encode({}));
    query("SET 001122334455 " + encode({}), encode({}));
    query("SET 001122334456 1 0" + fields, "ERROR DEVICE");
    for (auto invalid : {"0 1 1 50 600 4 1 8 -1 8", "0 2 1 50 600 4 1 8 -1 7",
                         "0 1 0 0 600 4 1 8 -1 7", "0 1 1 50 600 4 2 8 -1 7",
                         "0 1 1 50 600 4 1 8 -1 7 extra", "2147483648"})
        query(set + invalid, "ERROR PROFILE");
    assert(!m.writes);
    query(set + "0" + fields, "1 1" + fields);
    query(set + "0" + fields, "ERROR STALE");
    m = Memory{m.data};
    query("GET", "1 1" + fields);
    m.reject = true;
    query(set + "1 0 0 25 999 1 0 0 1 2", "ERROR STORAGE");
    m.reject = false;
    m.drop = true;
    query(set + "1 0 0 25 999 1 0 0 1 2", "ERROR STORAGE");
    query("GET", "1 1" + fields);
    m.data = "bad";
    query("SET 001122334455 " + encode({}), "ERROR STORAGE");
    assert(m.writes == 2);
}
