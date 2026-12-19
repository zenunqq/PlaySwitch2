#include "PlaySwitch2/ButtonMapping.hpp"

#include <algorithm>
#include <sstream>

#include "StringUtil.hpp"

namespace playswitch2 {
namespace {

constexpr std::array<std::string_view, kGameButtonCount> kGameNames{
    "a", "b", "x", "y", "l", "r", "zl", "zr", "plus", "minus", "left_stick", "right_stick"};

constexpr std::array<std::string_view, kPadButtonCount> kPadNames{
    "cross", "circle", "square", "triangle", "l1", "r1", "l2", "r2", "l3", "r3", "options", "create", "touchpad"};

template <std::size_t N>
std::optional<int> IndexOf(const std::array<std::string_view, N>& names, std::string_view wanted) {
    const auto it = std::find(names.begin(), names.end(), wanted);
    if (it == names.end()) return std::nullopt;
    return static_cast<int>(it - names.begin());
}

}  // namespace

std::string_view GameButtonName(GameButton button) { return kGameNames[static_cast<std::size_t>(button)]; }

std::string_view PadButtonName(PadButton button) { return kPadNames[static_cast<std::size_t>(button)]; }

std::optional<GameButton> ParseGameButton(std::string_view name) {
    const auto index = IndexOf(kGameNames, name);
    if (!index) return std::nullopt;
    return static_cast<GameButton>(*index);
}

std::optional<PadButton> ParsePadButton(std::string_view name) {
    const auto index = IndexOf(kPadNames, name);
    if (!index) return std::nullopt;
    return static_cast<PadButton>(*index);
}

ButtonMapping ButtonMapping::Default() {
    return ButtonMapping({PadButton::Circle, PadButton::Cross, PadButton::Triangle, PadButton::Square,
                          PadButton::L1, PadButton::R1, PadButton::L2, PadButton::R2, PadButton::Options,
                          PadButton::Touchpad, PadButton::L3, PadButton::R3});
}

std::optional<GameButton> ButtonMapping::GameFor(PadButton pad) const {
    for (int game = 0; game < kGameButtonCount; ++game) {
        if (pads_[static_cast<std::size_t>(game)] == pad) return static_cast<GameButton>(game);
    }
    return std::nullopt;
}

ButtonMapping ButtonMapping::Assign(GameButton game, PadButton pad) const {
    ButtonMapping result = *this;
    const PadButton previous = result.PadFor(game);
    if (const auto holder = result.GameFor(pad); holder && *holder != game) {
        result.pads_[static_cast<std::size_t>(*holder)] = previous;
    }
    result.pads_[static_cast<std::size_t>(game)] = pad;
    return result;
}

std::string ButtonMapping::Serialize() const {
    std::ostringstream out;
    for (int game = 0; game < kGameButtonCount; ++game) {
        if (game != 0) out << ';';
        out << kGameNames[static_cast<std::size_t>(game)] << '=' << PadButtonName(pads_[static_cast<std::size_t>(game)]);
    }
    return out.str();
}

ButtonMapping ButtonMapping::Parse(std::string_view text) {
    std::array<std::optional<PadButton>, kGameButtonCount> assigned{};
    std::array<bool, kPadButtonCount> used{};

    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t end = text.find(';', start);
        const std::string_view entry =
            text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        if (!entry.empty()) {
            const std::size_t equals = entry.find('=');
            if (equals == std::string_view::npos) throw MappingError("malformed entry: " + std::string(entry));
            const std::string game_name = text::ToLower(text::Trim(std::string(entry.substr(0, equals))));
            const std::string pad_name = text::ToLower(text::Trim(std::string(entry.substr(equals + 1))));
            const auto game = ParseGameButton(game_name);
            const auto pad = ParsePadButton(pad_name);
            if (!game) throw MappingError("unknown game button: " + game_name);
            if (!pad) throw MappingError("unknown pad button: " + pad_name);
            if (assigned[static_cast<std::size_t>(*game)]) throw MappingError("game button repeated: " + game_name);
            if (used[static_cast<std::size_t>(*pad)]) throw MappingError("pad button used twice: " + pad_name);
            assigned[static_cast<std::size_t>(*game)] = *pad;
            used[static_cast<std::size_t>(*pad)] = true;
        }
        if (end == std::string_view::npos) break;
        start = end + 1;
    }

    std::array<PadButton, kGameButtonCount> pads{};
    for (int game = 0; game < kGameButtonCount; ++game) {
        if (!assigned[static_cast<std::size_t>(game)]) {
            throw MappingError("missing game button: " +
                               std::string(GameButtonName(static_cast<GameButton>(game))));
        }
        pads[static_cast<std::size_t>(game)] = *assigned[static_cast<std::size_t>(game)];
    }
    return ButtonMapping(pads);
}

}  // namespace playswitch2
