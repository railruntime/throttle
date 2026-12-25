// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "board.hpp"
#include "input_profile.hpp"
#include "menu.hpp"

namespace railruntime::throttle {

// Debounced levels, except for the signed delta since the last poll.
// The adapter must invalidate old feedback on loss, restart or change of owner.
struct Controls {
    std::int16_t turns{};
    bool press{}, menu{}, stop{}, reverse{};
    std::array<bool, 3> keys{};
    bool valid{true};
};
struct Observation {
    wire::Motion motion{wire::Motion::unknown};
    // Supply both only with current state for this locomotive.
    const control::FunctionProfile* slots{};
    std::uint8_t active{};
};

// Translate physical gestures to the existing panel without issuing packets
// directly. The shared controller and decoder retain all authority checks.
class GestureMapper {
public:
    explicit GestureMapper(InputProfile profile) noexcept : profile_(profile) {
        menu_.step = profile.step;
    }
    const Menu& menu() const noexcept { return menu_; }
    bool translate(Inputs& out, Controls in, Observation observation,
                   control::Display status, int last) noexcept {
        observation_ = observation;
        const bool valid = sample(out, in, status, last);
        previous_ = in;
        return valid;
    }

private:
    void function(Inputs& out, unsigned slot, bool lever) const noexcept {
        if (!observation_.slots || slot >= observation_.slots->size()) return;
        const int duration = (*observation_.slots)[slot];
        if (duration < 0 || (lever && duration == 0)) return;
        out.function = Function{slot, duration > 0 || !(observation_.active & (1u << slot))};
    }

    bool sample(Inputs& out, const Controls& in, control::Display status, int last) noexcept {
        const bool accepted = status == control::Display::accepted;
        const bool press = in.press && !previous_.press;
        const int turns = profile_.invert_encoder ? -int(in.turns) : int(in.turns);
        out.reverse = profile_.dial == Dial::direction_switch ? in.reverse : last < 0;
        // A normal zero cannot supersede an outstanding request. Stop can.
        out.stop = in.stop || (press && status == control::Display::uncertain);
        if (!profile_.valid() || !in.valid || out.stop || previous_.stop || !previous_.valid) {
            menu_.close();
            neutral_ = false;
            return profile_.valid() && in.valid;
        }
        if (!accepted) neutral_ = false;
        if (!accepted || last || observation_.motion != wire::Motion::stationary)
            confirmed_ = false;
        if (accepted && last) last_sign_ = last < 0 ? -1 : 1;
        if (status == control::Display::uncertain) return true;
        if (press && last) {
            out.detents = -1000;
            return true;
        }
        if (in.menu && !previous_.menu && !last) {
            menu_.back();
            neutral_ = false;
            return true;
        }
        if (menu_.page != Menu::drive) {
            neutral_ = false;
            if (turns) menu_.scroll(turns);
            else if (press) {
                const auto action = menu_.select();
                if (action == Menu::claim) {
                    out.claim = true;
                    menu_.close();
                } else if (action == Menu::function && accepted) {
                    function(out, static_cast<unsigned>(menu_.cursor), false);
                }
            }
            return true;
        }
        if (!accepted) return true;
        const bool stationary = observation_.motion == wire::Motion::stationary;
        const bool armed = neutral_ && stationary;
        // Discard overshoot and require an idle sample after acknowledged zero.
        neutral_ = !last && stationary && !turns && !in.press;
        if (in.press) {
            if (press && stationary && !last && !turns) confirmed_ = true;
            return true;
        }
        if (turns) {
            if (!last && !armed) return true;
            int delta = turns;
            if (profile_.dial == Dial::signed_speed) {
                if (!last) out.reverse = turns < 0;
                if (out.reverse) delta = -delta;
            }
            if (!last && profile_.confirm_reversal && last_sign_ &&
                last_sign_ != (out.reverse ? -1 : 1) && !confirmed_) return true;
            const int multiplier = last && delta >= 4 ? profile_.fast_multiplier : 1;
            out.detents = static_cast<std::int16_t>(
                std::clamp(delta * static_cast<int>(menu_.step) * multiplier, -1000, 1000));
            return true;
        }
        for (unsigned i = 0; i < in.keys.size(); ++i) {
            if (!in.keys[i] || previous_.keys[i]) continue;
            const auto key = profile_.keys[i];
            if (key == Binding::unused) continue;
            if (key == Binding::renew) out.keep = true;
            else function(out, static_cast<unsigned>(key), i == 2);
            break;
        }
        return true;
    }

    const InputProfile profile_;
    Menu menu_{};
    Controls previous_{};
    Observation observation_{};
    int last_sign_{};
    bool neutral_{}, confirmed_{};
};

class OperatorPanel final : private Board {
public:
    explicit OperatorPanel(control::Throttle& cab, InputProfile profile = standard) noexcept
        : cab_(cab), mapper_(profile), panel_(*this, cab, 1, profile.limit) {}
    OperatorPanel(const OperatorPanel&) = delete;
    OperatorPanel& operator=(const OperatorPanel&) = delete;

    [[nodiscard]] control::Outbound poll(control::Tick now, Controls controls,
            Observation observation = {}, const control::Outbound& offer = {},
            std::string_view sender = {}) noexcept {
        current_ = controls;
        observation_ = observation;
        auto packet = panel_.poll(now, offer, sender);
        return packet;
    }
    const Screen& screen() const noexcept { return screen_; }
    const Menu& menu() const noexcept { return mapper_.menu(); }

private:
    void render(const Screen& s) noexcept override { screen_ = s; }

    bool sample(Inputs& out) noexcept override {
        return mapper_.translate(out, current_, observation_, cab_.display(), cab_.acknowledged_demand());
    }

    control::Throttle& cab_;
    GestureMapper mapper_;
    Panel panel_;
    Screen screen_{};
    Controls current_{};
    Observation observation_{};
};
}  // namespace railruntime::throttle
