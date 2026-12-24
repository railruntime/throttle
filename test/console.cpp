// SPDX-License-Identifier: GPL-3.0-only
// Run one request per process. The harness supplies a simulated flash record.
#include "profile_console.hpp"
#include <iostream>

using namespace railruntime::throttle;
struct Record {
    std::string line;
    bool load(Saved& s) const {
        if (!line.empty()) return decode(line, s);
        s = {};
        return true;
    }
    bool save(const Saved& s) {
        line = encode(s);
        return true;
    }
};

int main() {
    Record record;
    std::string command;
    if (!std::getline(std::cin, record.line) || !std::getline(std::cin, command)) return 1;
    const auto reply = profile_command(record, "001122334455", command);
    std::cout << reply << '\n' << record.line << '\n';
}
