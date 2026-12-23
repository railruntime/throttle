// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"

void check_board();

int main() {
    check_board();
    return railruntime::throttle::self_test() ? 0 : 1;
}
