// SPDX-License-Identifier: GPL-3.0-only
#include "simulation.hpp"

int main() {
    return railruntime::throttle::self_test() ? 0 : 1;
}
