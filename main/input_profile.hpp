// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>

namespace railruntime::throttle {

// Physical order: left key, right key, spring-return lever.
// Slot behavior comes from the locomotive. A lever must use a pulsed slot.
enum class Dial { signed_speed, direction_switch };
enum class Binding : int { unused = -1, f0, f1, f2, f3, f4, f5, f6, f7, renew };
struct InputProfile {
    Dial dial = Dial::signed_speed;
    bool invert_encoder = false;
    unsigned step = 25;  // thousandths per detent
    int limit = 1000;
    unsigned fast_multiplier = 1;  // only for 4+ detents increasing nonzero demand
    bool confirm_reversal = false;  // also require a click at rest
    std::array<Binding, 3> keys{Binding::f0, Binding::f1, Binding::f2};

    constexpr bool valid() const noexcept {
        if ((dial != Dial::signed_speed && dial != Dial::direction_switch) ||
            step == 0 || step > 1000 || limit < 1 || limit > 1000 ||
            fast_multiplier < 1 || fast_multiplier > 4) return false;
        for (auto key : keys)
            if (key < Binding::unused || key > Binding::renew) return false;
        return keys[2] != Binding::renew;
    }
};

inline constexpr InputProfile standard{};
static_assert(standard.valid());
}  // namespace railruntime::throttle
