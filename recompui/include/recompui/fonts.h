#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace recompui {
// UI thread only. Owns the data until after RmlUi shuts down. Identical repeated
// registrations are harmless; a different face must use a different family.
bool load_font_from_bytes(std::string family, std::vector<uint8_t> bytes);
// Nearest available fixed colour strike; zero for other/unregistered fonts.
int snap_font_size(std::string family, float requested_pixels);
// Optional optical alignment using cached glyph ink bounds.
bool font_text_center_offset(std::string family, int size, std::string_view text, float& x, float& y);
// Internal: called after Rml::Shutdown(), never while a font can still be used.
void release_loaded_font_bytes();
}
