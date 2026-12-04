#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace recompui {
// UI thread only. Owns the data until after RmlUi shuts down. Identical repeated
// registrations are harmless; a different face must use a different family.
bool load_font_from_bytes(std::string family, std::vector<uint8_t> bytes);
// Internal: called after Rml::Shutdown(), never while a font can still be used.
void release_loaded_font_bytes();
}
