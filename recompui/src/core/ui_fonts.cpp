#include "recompui/fonts.h"
#include <RmlUi/Core.h>
#include <map>
#include <array>
#include <cctype>
#include <cmath>
#include <algorithm>
#include <limits>
#include <ft2build.h>
#include FT_FREETYPE_H

namespace recompui {
namespace {
struct Face {
    std::vector<uint8_t> bytes;
    int size = 0, ascent = 0, descent = 0;
    std::vector<int> sizes;
    // Advance plus actual nontransparent ink bounds, in first-strike pixels.
    std::map<uint32_t, std::array<int,5>> ink;
};
std::map<std::string, Face> loaded_fonts;
std::string normalize(std::string family) {
    std::transform(family.begin(),family.end(),family.begin(),[](unsigned char c){return std::tolower(c);});
    return family;
}
}
bool load_font_from_bytes(std::string family, std::vector<uint8_t> bytes) {
    if (family.empty() || bytes.empty()) return false;
    family = normalize(std::move(family));
    if (auto found = loaded_fonts.find(family); found != loaded_fonts.end())
        return found->second.bytes == bytes;
    Face metadata;
    FT_Library library;
    if (FT_Init_FreeType(&library)) return false;
    FT_Face face;
    const auto error = FT_New_Memory_Face(library,bytes.data(),bytes.size(),0,&face);
    if (!error) {
        if (FT_HAS_COLOR(face) && !FT_IS_SCALABLE(face) && face->num_fixed_sizes && !FT_Select_Size(face,0)) {
            for (int i=0;i<face->num_fixed_sizes;++i) metadata.sizes.push_back(face->available_sizes[i].y_ppem/64);
            metadata.size = face->available_sizes[0].y_ppem / 64;
            metadata.ascent = face->size->metrics.ascender / 64;
            metadata.descent = -face->size->metrics.descender / 64;
            FT_UInt index;
            for (auto cp=FT_Get_First_Char(face,&index); index; cp=FT_Get_Next_Char(face,cp,&index)) {
                if (FT_Load_Char(face,cp,FT_LOAD_COLOR|FT_LOAD_RENDER)) continue;
                const auto& bitmap=face->glyph->bitmap;
                if (bitmap.width && bitmap.pixel_mode!=FT_PIXEL_MODE_BGRA) continue;
                std::array<int,5> bounds{int(face->glyph->advance.x/64),int(bitmap.width),int(bitmap.rows),0,0};
                for (unsigned y=0;y<bitmap.rows;++y)for (unsigned x=0;x<bitmap.width;++x)
                    if (bitmap.buffer[y*bitmap.pitch+x*4+3]) {
                        bounds[1]=std::min(bounds[1],int(x));bounds[2]=std::min(bounds[2],int(y));
                        bounds[3]=std::max(bounds[3],int(x+1));bounds[4]=std::max(bounds[4],int(y+1));
                    }
                bounds[1]+=face->glyph->bitmap_left;bounds[3]+=face->glyph->bitmap_left;
                bounds[2]-=face->glyph->bitmap_top;bounds[4]-=face->glyph->bitmap_top;
                metadata.ink.emplace(uint32_t(cp),bounds);
            }
        }
        FT_Done_Face(face);
    }
    FT_Done_FreeType(library);
    if (error) return false;
    metadata.bytes=std::move(bytes);
    auto [entry, inserted] = loaded_fonts.emplace(std::move(family), std::move(metadata));
    if (!Rml::LoadFontFace(entry->second.bytes, entry->first, Rml::Style::FontStyle::Normal,
                           Rml::Style::FontWeight::Normal, false)) {
        loaded_fonts.erase(entry);
        return false;
    }
    return true;
}
int snap_font_size(std::string family, float requested_pixels) {
    const auto found=loaded_fonts.find(normalize(std::move(family)));
    if(found==loaded_fonts.end() || found->second.sizes.empty() || !std::isfinite(requested_pixels)) return 0;
    const auto requested=std::round(requested_pixels);
    int nearest=0;
    for(int size:found->second.sizes)
        if(!nearest || std::abs(size-requested)<std::abs(nearest-requested) ||
           (std::abs(size-requested)==std::abs(nearest-requested) && size>nearest)) nearest=size;
    return nearest;
}
bool font_text_center_offset(std::string family, int size, std::string_view text, float& x, float& y) {
    const auto found=loaded_fonts.find(normalize(std::move(family)));
    if(found==loaded_fonts.end() || !found->second.size) return false;
    const auto& face=found->second;
    int pen=0,left=std::numeric_limits<int>::max(),top=left,right=-left,bottom=right;
    for(auto it=Rml::StringIteratorU8(Rml::StringView(text.data(),text.data()+text.size()));it;++it) {
        const auto glyph=face.ink.find(uint32_t(*it));
        if(glyph==face.ink.end()) return false; // Mixed fallback text retains normal layout.
        const auto& b=glyph->second;
        if(b[3]>b[1] && b[4]>b[2]) {
            left=std::min(left,pen+b[1]);right=std::max(right,pen+b[3]);
            top=std::min(top,b[2]);bottom=std::max(bottom,b[4]);
        }
        pen+=b[0];
    }
    if(right<left) return false;
    const float scale=float(size)/face.size;
    x=(pen-left-right)*scale/2;
    y=(face.descent-face.ascent-top-bottom)*scale/2;
    return true;
}
void release_loaded_font_bytes() { loaded_fonts.clear(); }
}
