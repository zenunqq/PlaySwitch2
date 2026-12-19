#include "PlaySwitch2/ContentVersion.hpp"

#include <cstdio>

namespace playswitch2 {
namespace {

std::optional<unsigned> ParseField(std::string_view field, std::size_t width) {
    if (field.size() != width) return std::nullopt;
    unsigned value = 0;
    for (const char c : field) {
        if (c < '0' || c > '9') return std::nullopt;
        value = value * 10 + static_cast<unsigned>(c - '0');
    }
    return value;
}

}  // namespace

std::string ContentVersion::ToString() const {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%02u.%03u.%03u", parts[0], parts[1], parts[2]);
    return buffer;
}

std::optional<ContentVersion> ParseContentVersion(std::string_view text) {
    constexpr std::array<std::size_t, 3> kWidths{2, 3, 3};
    ContentVersion version;
    std::size_t start = 0;
    for (std::size_t index = 0; index < 3; ++index) {
        const std::size_t end = text.find('.', start);
        const bool last = index == 2;
        if (last != (end == std::string_view::npos)) return std::nullopt;
        const std::string_view field =
            text.substr(start, end == std::string_view::npos ? std::string_view::npos : end - start);
        const auto value = ParseField(field, kWidths[index]);
        if (!value) return std::nullopt;
        version.parts[index] = *value;
        start = end + 1;
    }
    return version;
}

UpdateDecision DecideUpdate(std::string_view installed, std::string_view available) {
    const auto current = ParseContentVersion(installed);
    if (!current) return UpdateDecision::BadInstalledVersion;
    const auto latest = ParseContentVersion(available);
    if (!latest) return UpdateDecision::BadAvailableVersion;
    return *current < *latest ? UpdateDecision::Available : UpdateDecision::UpToDate;
}

}  // namespace playswitch2
