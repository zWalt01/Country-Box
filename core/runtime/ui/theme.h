// Country-Box: the jungle skin of the in-game menu. Everything is drawn with ImDrawList (no image files); the art is
// Country-Box's own, nothing from the games. s: the menu scale (1 at 1080 lines). Present path only.
#pragma once
#include "imgui.h"

extern ImFont *g_title_font;   // Russo One (menu.cpp fonts_up)

void theme_plank(ImDrawList *dl, ImVec2 a, ImVec2 b, float s);                 // a wooden board
void theme_panel(ImDrawList *dl, ImVec2 a, ImVec2 b, float s);                 // wood frame, dark green inside
void theme_leaves(ImDrawList *dl, ImVec2 at, float angle, float len, int n);   // a fan of leaves
void theme_bananas(ImDrawList *dl, ImVec2 at, float s);
void theme_barrel(ImDrawList *dl, ImVec2 c, float h, ImFont *font, const char *carved = "CB");
void theme_restart_icon(ImDrawList *dl, ImVec2 c, float r, ImU32 col);
// A gamepad button badge with its letter, then the text; returns the width used.
float theme_hint(ImDrawList *dl, ImVec2 at, const char *button, const char *text, bool gold, float s);
// A shoulder button badge (LB / RB) with its top left corner at a.
void theme_shoulder(ImDrawList *dl, ImVec2 a, ImVec2 size, const char *text, bool hot, float s);
float theme_hint_width(const char *text, float s);
