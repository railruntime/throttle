// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "input_profile.hpp"

namespace railruntime::throttle {
[[nodiscard]] bool self_test(InputProfile profile = standard) noexcept;
}
