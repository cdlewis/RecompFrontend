#include "recompui/fonts.h"
#include <RmlUi/Core.h>
#include <algorithm>
#include <cctype>
#include <map>

namespace recompui {
namespace {
std::map<std::string, std::vector<uint8_t>> loaded_fonts;
std::string normalize(std::string family) {
    std::transform(family.begin(), family.end(), family.begin(), [](unsigned char c) { return std::tolower(c); });
    return family;
}
}
bool load_font_from_bytes(std::string family, std::vector<uint8_t> bytes) {
    if (family.empty() || bytes.empty()) return false;
    family = normalize(std::move(family));
    if (auto found = loaded_fonts.find(family); found != loaded_fonts.end()) return found->second == bytes;
    auto [entry, inserted] = loaded_fonts.emplace(std::move(family), std::move(bytes));
    if (!Rml::LoadFontFace(entry->second, entry->first, Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Normal, false)) {
        loaded_fonts.erase(entry);
        return false;
    }
    return true;
}
void release_loaded_font_bytes() { loaded_fonts.clear(); }
}
