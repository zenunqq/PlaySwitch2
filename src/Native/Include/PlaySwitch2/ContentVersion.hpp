#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace playswitch2 {

struct ContentVersion {
    std::array<unsigned, 3> parts{0, 0, 0};

    bool operator==(const ContentVersion& other) const { return parts == other.parts; }
    bool operator<(const ContentVersion& other) const { return parts < other.parts; }

    std::string ToString() const;
};

std::optional<ContentVersion> ParseContentVersion(std::string_view text);

enum class UpdateDecision { UpToDate, Available, BadInstalledVersion, BadAvailableVersion };

UpdateDecision DecideUpdate(std::string_view installed, std::string_view available);

}  // namespace playswitch2
