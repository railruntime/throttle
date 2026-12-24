// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"

void check_profiles();
void check_board();
void check_operator_panel();

int main() {
    check_profiles();
    check_board();
    check_operator_panel();
    return railruntime::throttle::self_test() ? 0 : 1;
}
