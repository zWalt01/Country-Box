// Country-Box launcher: characters the built-in font lacks (folder names in Japanese, Chinese, Korean, ...). Dear ImGui
// bakes a fixed set of glyphs, and all of CJK at five sizes is far too much, so only the characters that are actually
// shown are added, from fonts already on the system.
#pragma once
#include <cstddef>
#include <string>
#include "imgui.h"

// Call with any text that may come from the player's files before it is measured or drawn.
void glyphs_want(const char *utf8);
inline void glyphs_want(const std::string &s) { glyphs_want(s.c_str()); }

// True once after new characters were asked for: rebuild the fonts (not between NewFrame and Render).
bool glyphs_changed();

// Merges the wanted characters into the font added last, at px pixels: from the built-in font, then system fonts.
void glyphs_merge(float px, const void *builtin, int builtin_size);

// The launcher's own Chinese, Japanese and Korean text has fonts of its own (cjk_fonts.cpp, one per language, because
// the Han characters are drawn differently in each), so it reads right on a system with no CJK font. Which one comes
// first is the language set here ("ja", "ko", "zh-Hans" or "zh-Hant"); the system's fonts follow for everything else.
void glyphs_set_cjk_language(const char *code);
struct EmbeddedFont {
    const char *lang;
    const unsigned char *data;
    size_t size;
};
extern const EmbeddedFont kEmbeddedCjk[];
extern const int kEmbeddedCjkCount;

// The ranges the built-in font is always baked with.
extern const ImWchar kBaseRanges[];
