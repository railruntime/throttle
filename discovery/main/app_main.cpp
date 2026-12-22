// SPDX-License-Identifier: GPL-3.0-only
#include "radio.hpp"

extern "C" void app_main() {
    using namespace railruntime::discovery;
    run(Role::throttle, CONFIG_RR_LOCAL_ID, CONFIG_RR_PEER_ID);
}
