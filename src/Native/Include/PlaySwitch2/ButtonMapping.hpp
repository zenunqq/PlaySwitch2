#pragma once

#include <array>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace playswitch2 {

class MappingError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class GameButton : int {
    A, B, X, Y, L, R, ZL, ZR, Plus, Minus, LeftStick, RightStick
};

enum class PadButton : int {
    Cross, Circle, Square, Triangle, L1, R1, L2, R2, L3, R3, Options, Create, Touchpad
};

inline constexpr int kGameButtonCount = 12;
inline constexpr int kPadButtonCount = 13;

std::string_view GameButtonName(GameButton button);
std::string_view PadButtonName(PadButton button);
std::optional<GameButton> ParseGameButton(std::string_view name);
std::optional<PadButton> ParsePadButton(std::string_view name);

class ButtonMapping {
public:
    static ButtonMapping Default();

    PadButton PadFor(GameButton game) const { return pads_[static_cast<std::size_t>(game)]; }
    std::optional<GameButton> GameFor(PadButton pad) const;

    ButtonMapping Assign(GameButton game, PadButton pad) const;

    std::string Serialize() const;
    static ButtonMapping Parse(std::string_view text);

    bool operator==(const ButtonMapping& other) const { return pads_ == other.pads_; }

private:
    explicit ButtonMapping(std::array<PadButton, kGameButtonCount> pads) : pads_(pads) {}

    std::array<PadButton, kGameButtonCount> pads_;
};

}  // namespace playswitch2
