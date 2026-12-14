// Country-Box launcher: characters the built-in font lacks (folder names in Japanese, Chinese, Korean, ...). Dear ImGui
// bakes a fixed set of glyphs, and all of CJK at five sizes is far too much, so only the characters that are actually
// shown are added, from fonts already on the system.
#pragma once
#include <string>
#include "imgui.h"

// Call with any text that may come from the player's files before it is measured or drawn.
void glyphs_want(const char *utf8);
inline void glyphs_want(const std::string &s) { glyphs_want(s.c_str()); }

// True once after new characters were asked for: rebuild the fonts (not between NewFrame and Render).
bool glyphs_changed();

// Merges the wanted characters into the font added last, at px pixels: from the built-in font, then system fonts.
void glyphs_merge(float px, const void *builtin, int builtin_size);

// The ranges the built-in font is always baked with.
extern const ImWchar kBaseRanges[];
