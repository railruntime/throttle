// SPDX-License-Identifier: GPL-3.0-only
#include "bench.hpp"

extern "C" void app_main() {
    railruntime::pairing::run(railruntime::pairing::Role::throttle);
}
