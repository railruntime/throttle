// SPDX-License-Identifier: GPL-3.0-only
#include "wireless.hpp"

extern "C" void app_main() {
    railruntime::wireless::run(railruntime::pairing::Role::throttle);
}
