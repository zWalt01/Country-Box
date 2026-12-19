// From fe3h-pc-recomp runtime/ui/option_rows.cpp @ 47ef99126793dbd13e4a475feb910a13ef6639b8 (MIT, Copyright (c) 2026 Jeff Aigner), copied with fe3h renamed to mp4 only.
// From totk-pc-recomp runtime/ui/option_rows.cpp @ c944f9f94520874f2a669add30dd08d29ee9f7b5 (MIT, Copyright (c) 2026 Valiantsin Dzerakh), copied with totk renamed to fe3h only. Country-Box: the "default" mark follows this machine's default (cfg_default).
// Two-pane settings pages (option_rows.h): rows on the left, the selected or hovered row's description on the right.
// Country-Box: a choice of three or more values is a drop-down (dropdown_list below) instead of a left / right stepper.
//
// Adapted from SavageWindRecomp's runtime/ui/option_rows.mm (https://github.com/Revivedx/SavageWindRecomp @
// 575ad88e02f9a89a9a885d90039d48af33c982f4, MIT, Copyright (c) 2026 Revivedx and the Savage Wind Recomp contributors,
// Copyright (c) 2026 Peiikai): the row look, the two panes, the left / right stepping and the hold speed-up. The rows
// read and write cfg keys instead of a settings struct, take their text from the menu catalog (menu_text), and show
// the default, "after restart" and environment notes; the text field, radio and on-screen keyboard rows are not ported.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "imgui.h"
#include "imgui_internal.h"   // SetKeyOwner, SetFocusID, NavCursorVisible

#include "ui/option_rows.h"

extern "C" {
#include "cfg.h"
#include "platform/platform.h"
#include "ui_text.h"
// host.h pulls in cpu.h, which is C only: the one function needed from it, as declared there.
void rt_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
}

static const ImU32 kGold = IM_COL32(236, 194, 84, 255);
static const ImU32 kDim = IM_COL32(150, 150, 140, 255);
static const ImU32 kGrey = IM_COL32(110, 110, 102, 255);
static const ImU32 kArrowOrange = IM_COL32(255, 106, 20, 255);
// the same pulse as the launcher: 76ms up to orange at 110%, 100ms hold, 114ms back
static constexpr float kArrowIn = 0.076f, kArrowHold = 0.100f, kArrowOut = 0.114f;
static constexpr float kArrowPulse = kArrowIn + kArrowHold + kArrowOut;

static float g_scale = 1;
static bool g_focus_req, g_take_first;   // opt_focus_first: requested / this page's first row takes it
static char g_focus_key[64];             // opt_focus_key: the row that takes the cursor when it is next drawn
static bool g_held;                      // the last row's left / right has been held a while (steppers go faster)
static float g_bottom;                   // opt_reserve_bottom: kept free under the panes
static bool g_disable_next;              // opt_disable_next: the next row is greyed out with g_disable_note
static UiTextId g_disable_note;
static char g_extra[512];                // opt_desc_extra_next: appended to the next row's description
static char g_row_extra[512];            // the row being drawn's
static char g_pulse_key[64];             // the row whose arrow is pulsing
static int g_pulse_dir;                  // -1 left, +1 right
static double g_pulse_at = -1000;
static int g_dd_stamp = -100;            // the last frame a drop-down list was open (opt_popup_open)

// The description pane: this frame's hovered and selected rows, the page's first row, and the last one shown.
struct Desc { char text[512]; };
static Desc g_hover, g_focus, g_first, g_shown;

// disabled: the note of a row opt_disable_next greyed out, else NULL.
static void desc_set(Desc &d, UiTextId desc, const char *key, const CfgMeta *m, const char *disabled) {
    int n = snprintf(d.text, sizeof d.text, "%s", menu_text(desc));
    if (n < 0 || n >= (int)sizeof d.text) return;
    if (disabled)
        snprintf(d.text + n, sizeof d.text - n, "\n\n%s", disabled);
    else if (cfg_from_env(key))
        snprintf(d.text + n, sizeof d.text - n, "\n\n%s %s", menu_text(UI_MENU_SET_BY_ENV), key);
    else if (m && !m->live)
        snprintf(d.text + n, sizeof d.text - n, "\n\n%s", menu_text(UI_MENU_AFTER_RESTART));
    n = (int)strlen(d.text);
    if (g_row_extra[0] && n < (int)sizeof d.text) snprintf(d.text + n, sizeof d.text - n, "\n\n%s", g_row_extra);
}

void opt_desc_extra_next(const char *text) { snprintf(g_extra, sizeof g_extra, "%s", text ? text : ""); }

static ImU32 mix_col(ImU32 a, ImU32 b, float t) {
    ImVec4 x = ImGui::ColorConvertU32ToFloat4(a), y = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(x.x + (y.x - x.x) * t, x.y + (y.y - x.y) * t, x.z + (y.z - x.z) * t,
                                                 x.w + (y.w - x.w) * t));
}

// 0 at rest, 1 while the arrow of this row and side is fully orange and 10% bigger.
static float arrow_amount(const char *key, int side) {
    if (g_pulse_dir != side || strcmp(key, g_pulse_key) != 0) return 0;
    float age = (float)(ImGui::GetTime() - g_pulse_at);
    if (age < 0 || age >= kArrowPulse) return 0;
    float e = age < kArrowIn ? age / kArrowIn : age < kArrowIn + kArrowHold ? 1.f : (kArrowPulse - age) / kArrowOut;
    return e * e * (3.f - 2.f * e);
}

static void arrow_tri(ImDrawList *dl, ImVec2 a, ImVec2 b, ImVec2 c, float hot, ImU32 rest) {
    float k = 1.f + 0.1f * hot;
    ImVec2 o((a.x + b.x + c.x) / 3.f, (a.y + b.y + c.y) / 3.f);
    auto s = [&](ImVec2 p) { return ImVec2(o.x + (p.x - o.x) * k, o.y + (p.y - o.y) * k); };
    dl->AddTriangleFilled(s(a), s(b), s(c), hot > 0 ? mix_col(rest, kArrowOrange, hot) : rest);
}

// step -1 pulses the left arrow, anything else the right one (A and a click cycle forward).
static void pulse_arrow(const char *key, int step) {
    snprintf(g_pulse_key, sizeof g_pulse_key, "%s", key);
    g_pulse_dir = step < 0 ? -1 : 1;
    g_pulse_at = ImGui::GetTime();
}

void opt_focus_first(void) { g_focus_req = true; }

void opt_focus_key(const char *key) { snprintf(g_focus_key, sizeof g_focus_key, "%s", key); }

void opt_reserve_bottom(float h) { g_bottom = h; }

void opt_disable_next(UiTextId note) {
    g_disable_next = true;
    g_disable_note = note;
}

void opt_begin(const char *id, float scale) {
    g_scale = scale;
    g_take_first = g_focus_req;
    g_focus_req = false;
    if (g_take_first) ImGui::NavMoveRequestCancel();   // this frame's move goes to the first row instead
    g_hover.text[0] = g_focus.text[0] = g_first.text[0] = 0;
    ImVec2 avail = ImGui::GetContentRegionAvail();
    avail.y -= g_bottom;
    ImGui::PushID(id);
    ImGui::BeginChild("##rows", ImVec2(avail.x * 0.58f, avail.y), ImGuiChildFlags_NavFlattened);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 5 * scale));
}

void opt_end(void) {
    ImGui::PopStyleVar();
    ImGui::EndChild();
    // the hovered row (mouse) wins, else the selected one (controller), else the last shown, else the first row
    if (g_hover.text[0]) g_shown = g_hover;
    else if (g_focus.text[0]) g_shown = g_focus;
    else if (!g_shown.text[0]) g_shown = g_first;
    ImGui::SameLine(0, 0);
    ImVec2 p = ImGui::GetCursorScreenPos(), avail = ImGui::GetContentRegionAvail();
    avail.y -= g_bottom;
    float gap = 24 * g_scale;
    ImGui::GetWindowDrawList()->AddLine(ImVec2(p.x + gap * 0.5f, p.y), ImVec2(p.x + gap * 0.5f, p.y + avail.y),
                                        IM_COL32(236, 194, 84, 110), 1.0f);
    ImGui::SetCursorScreenPos(ImVec2(p.x + gap, p.y));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14 * g_scale, 6 * g_scale));
    ImGui::BeginChild("##desc", ImVec2(0, avail.y), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoNav);
    ImGui::PopStyleVar();
    ImGui::PushTextWrapPos(0);
    ImGui::TextUnformatted(g_shown.text);
    ImGui::PopTextWrapPos();
    ImGui::EndChild();
    ImGui::PopID();
}

// The values of a drop-down row (a choice of three or more): one name per value, the one in effect and the default
// (-1: none), and where the pick goes (the index chosen this frame, else left at -1).
struct DropView {
    const char *const *names;
    int n, cur, def;
    int *pick;
};

// What a row shows besides its label.
struct RowView {
    const char *value;   // right side; "" for none
    bool is_default;     // the value is the setting's default: the "default" mark, the value not highlighted
    bool arrows;         // a stepper: < value >, the arrows click too
    bool open_left;      // false: that way is the end, the arrow is grey
    bool open_right;
    const char *note;    // under the value instead of the "default" mark; NULL for none
    const DropView *dd = nullptr;   // a drop-down: a chevron in place of the arrows, the list opens under the box
};

// The open list of a drop-down row: under the option box bb (over it when there is no room below), as wide as the box
// or the longest name, at most eight lines tall and then scrolling. The value in effect is gold and takes the cursor
// first; the default carries the "default" mark. A line picked (A, Enter or a click) goes to *d.pick and closes the
// list; B, Esc and a click outside close it without a pick (ImGui does that).
static void dropdown_list(ImGuiID pid, const ImRect &bb, const DropView &d) {
    const ImGuiStyle &st = ImGui::GetStyle();
    ImFont *font = ImGui::GetFont();
    float fs = ImGui::GetFontSize(), small = fs * 0.72f;
    float ih = floorf(fs * 1.8f), gap = 3 * g_scale, wpad = 8 * g_scale, side = 12 * g_scale;
    const char *mark = menu_text(UI_MENU_DEFAULT_MARK);
    float widest = 0, markw = font->CalcTextSizeA(small, FLT_MAX, 0, mark).x;
    for (int i = 0; i < d.n; i++) widest = fmaxf(widest, ImGui::CalcTextSize(d.names[i]).x);
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    // (centered names stay clear of the "default" mark at the right: room for it on both sides)
    float minw = fmaxf(bb.GetWidth(), widest + (d.def >= 0 ? 2 * (markw + 2 * side) : 0) + 2 * st.FramePadding.x + side);
    minw = fminf(minw, screen.x * 0.9f);
    float maxh = fminf((ih + gap) * 8 - gap + 2 * wpad, screen.y * 0.7f);
    // On a short window the list takes the larger side of the box (ImGui puts it below, else above) rather than being
    // pushed back on screen over its own row; three lines at the least.
    float room = fmaxf(screen.y - bb.Max.y, bb.Min.y) - 12 * g_scale;
    maxh = fminf(maxh, fmaxf(room, (ih + gap) * 3 - gap + 2 * wpad));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(st.FramePadding.x, wpad));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10 * g_scale);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, fmaxf(1.0f, floorf(g_scale)));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.05f, 0.08f, 0.07f, 0.98f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.93f, 0.76f, 0.33f, 0.6f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(minw, 0), ImVec2(FLT_MAX, maxh));
    bool open = ImGui::BeginComboPopup(pid, bb, ImGuiComboFlags_PopupAlignLeft);   // as ImGui::BeginCombo opens its list
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
    if (!open) return;

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(side, gap));
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.5f, 0.5f));   // the names are centered, as the value in the box is
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.93f, 0.76f, 0.33f, 0.20f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(1, 1, 1, 0.12f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.93f, 0.76f, 0.33f, 0.34f));
    for (int i = 0; i < d.n; i++) {
        bool sel = i == d.cur;
        ImGui::PushID(i);
        if (sel) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kGold));
        bool hit = ImGui::Selectable(d.names[i], sel, 0, ImVec2(0, ih));   // picking closes the list
        if (sel) {
            ImGui::PopStyleColor();
            ImGui::SetItemDefaultFocus();   // the cursor starts on the value in effect (and the list scrolls to it)
        }
        if (i == d.def) {
            ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddText(font, small, ImVec2(b.x - side - markw, a.y + (b.y - a.y - small) * 0.5f),
                                                kDim, mark);
        }
        if (hit) *d.pick = i;
        ImGui::PopID();
    }
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(2);
    ImGui::EndCombo();
}

// One row: draws it, handles A / click and left / right while selected. Returns 2 (A / click), -1 / +1 (left / right) or
// 0; always 0 for a row the environment fixes (greyed out, still selectable so its description shows).
static int row(const char *key, UiTextId label, UiTextId desc, const RowView &v) {
    const CfgMeta *m = cfg_meta(key);
    const char *disabled = g_disable_next ? menu_text(g_disable_note) : NULL;
    g_disable_next = false;
    snprintf(g_row_extra, sizeof g_row_extra, "%s", g_extra);
    g_extra[0] = 0;
    bool off = disabled || cfg_from_env(key) != 0;
    ImGui::PushID(key);
    const ImGuiID pid = ImGui::GetID("##dd");   // the drop-down list's id (dropdown_list)
    const bool is_dd = v.dd && v.dd->n > 0;
    ImVec2 p = ImGui::GetCursorScreenPos();
    // h whole pixels: ImGui truncates cursor positions, which rounds a fractional height the other way above the window's
    // top (negative y), so the page grew a pixel per row scrolled out and a row scrolled to the bottom was cut off
    float fs = ImGui::GetFontSize(), w = ImGui::GetContentRegionAvail().x, h = floorf(fs * 2.2f);
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0, 0, 0, 0));   // the row's own border shows the selection
    bool clicked = ImGui::InvisibleButton("##row", ImVec2(w, h), ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    bool to_key = g_focus_key[0] && !strcmp(key, g_focus_key);
    if (g_take_first || to_key) {
        ImGui::SetFocusID(ImGui::GetItemID(), ImGui::GetCurrentWindow());
        ImGui::SetNavCursorVisible(true);
        if (g_take_first) ImGui::SetScrollY(0);   // the page's top: text and a heading above the first row show
        else ImGui::ScrollToItem(ImGuiScrollFlags_KeepVisibleEdgeY);   // as a cursor move would (the last row whole)
        g_take_first = false;
        if (to_key) g_focus_key[0] = 0;
    }
    bool hov = ImGui::IsItemHovered(), foc = ImGui::IsItemFocused() && ImGui::GetCurrentContext()->NavCursorVisible;
    // A drop-down: A, Enter or a click (anywhere on the row) opens its list. While the list is open the cursor is in
    // it, so the row is kept lit and its description shown.
    bool popup = is_dd && !off && ImGui::IsPopupOpen(pid, ImGuiPopupFlags_None);
    if (is_dd && !off && clicked && !popup) {
        ImGui::OpenPopupEx(pid, ImGuiPopupFlags_None);
        popup = true;
    }
    bool lit = hov || foc || popup;
    // A click on a stepper is decided from which half of its option box it landed in. A and Enter still cycle
    // forward, and a toggle or a button still uses the whole row.
    bool by_mouse = clicked && ImGui::IsMouseReleased(0);
    int step = clicked && !off && !is_dd && (!by_mouse || !v.arrows) ? 2 : 0;
    g_held = false;
    if (foc && !off) {
        // the left stick arrives as the D-pad (menu.cpp pad_events)
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadDpadLeft) || ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) step = -1;
        if (ImGui::IsKeyPressed(ImGuiKey_GamepadDpadRight) || ImGui::IsKeyPressed(ImGuiKey_RightArrow)) step = 1;
        static const ImGuiKey steps[] = {ImGuiKey_GamepadDpadLeft, ImGuiKey_GamepadDpadRight, ImGuiKey_LeftArrow,
                                         ImGuiKey_RightArrow};
        for (ImGuiKey k : steps) {
            if (ImGui::GetKeyData(k)->DownDuration > 1.0f) g_held = true;
            // left and right belong to the row (navigation would otherwise move sideways into the description pane)
            ImGui::SetKeyOwner(k, ImGui::GetItemID());
        }
    }
    if (foc || popup) desc_set(g_focus, desc, key, m, disabled);
    if (hov) desc_set(g_hover, desc, key, m, disabled);
    if (!g_first.text[0]) desc_set(g_first, desc, key, m, disabled);

    ImDrawList *dl = ImGui::GetWindowDrawList();
    ImFont *font = ImGui::GetFont();
    float r = 9 * g_scale, pad = 16 * g_scale, small = fs * 0.72f;
    dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), lit ? IM_COL32(255, 255, 255, 22) : IM_COL32(0, 0, 0, 40), r);
    dl->AddRect(p, ImVec2(p.x + w, p.y + h),
                lit ? (off ? IM_COL32(236, 194, 84, 120) : kGold) : IM_COL32(255, 255, 255, off ? 18 : 38), r, 0,
                lit ? 2.0f : 1.0f);
    float ty = p.y + fs * 0.25f, ny = p.y + fs * 1.3f;   // the label line and the note line under it
    float right = p.x + w - pad;                         // the value's right edge
    float value_left = right;
    ImVec2 box0(p.x, p.y), box1(p.x + w, p.y + h);   // the option box (the drop-down list opens under it)
    bool boxed = false;
    if (v.arrows && v.value[0]) {   // one option box, the same width on every row
        // The arrows used to close in on the current text, so a short value and a long one were different sizes.
        boxed = true;
        float box_w = fminf(fs * 13.5f, w * 0.52f);
        ImVec2 b0(right - box_w, p.y + 4 * g_scale), b1(right, p.y + h - 4 * g_scale);
        dl->AddRectFilled(b0, b1, IM_COL32(0, 0, 0, 110), 8 * g_scale);
        // The value and the arrows share the box's centre. A caption ("default", or a note) is a second line under
        // the value, and that line is only reserved when there is one: an empty caption used to pin the value and
        // the arrows to the top of the box.
        float mid = (b0.x + b1.x) * 0.5f, box_cy = (b0.y + b1.y) * 0.5f;
        bool has_cap = v.note || v.is_default;
        float block = has_cap ? fs + 2.f * g_scale + small : fs;
        float value_y = box_cy - block * 0.5f;
        if (value_y < b0.y) value_y = b0.y;
        float aw = fs * 0.42f, edge = fs * 0.45f, cy = box_cy;
        float lx = b0.x + edge, rx = b1.x - edge - aw;
        auto side_col = [&](bool open) {
            if (off || !open) return kGrey;
            return lit ? kGold : IM_COL32(170, 170, 160, 255);
        };
        if (is_dd) {   // a drop-down: one chevron at the right, down while the list is shut and up while it is open
            float hw = aw * 0.85f, hh = aw * 0.5f, ccx = rx + aw * 0.5f;
            ImU32 cc = off ? kGrey : lit ? kGold : IM_COL32(170, 170, 160, 255);
            if (popup) dl->AddTriangleFilled(ImVec2(ccx - hw, cy + hh), ImVec2(ccx, cy - hh), ImVec2(ccx + hw, cy + hh), cc);
            else dl->AddTriangleFilled(ImVec2(ccx - hw, cy - hh), ImVec2(ccx + hw, cy - hh), ImVec2(ccx, cy + hh), cc);
        } else {
            arrow_tri(dl, ImVec2(lx, cy), ImVec2(lx + aw, cy - aw * 0.75f), ImVec2(lx + aw, cy + aw * 0.75f),
                      off ? 0.f : arrow_amount(key, -1), side_col(v.open_left));
            arrow_tri(dl, ImVec2(rx + aw, cy), ImVec2(rx, cy - aw * 0.75f), ImVec2(rx, cy + aw * 0.75f),
                      off ? 0.f : arrow_amount(key, 1), side_col(v.open_right));
        }
        float text_l = lx + aw + fs * 0.45f, text_r = rx - fs * 0.45f;
        auto center_in = [&](const char *t, float y, float size, ImU32 col) {
            float room = text_r - text_l, draw = size;
            float tw = font->CalcTextSizeA(draw, FLT_MAX, 0.0f, t).x;
            if (room > 8.f && tw > room) {
                draw = size * room / tw;
                tw = font->CalcTextSizeA(draw, FLT_MAX, 0.0f, t).x;
                if (tw > room && tw > 1.f) draw *= room / tw, tw = font->CalcTextSizeA(draw, FLT_MAX, 0.0f, t).x;
            }
            ImVec4 c(b0.x, b0.y, b1.x, b1.y);
            dl->AddText(font, draw, ImVec2(mid - tw * 0.5f, y), col, t, NULL, 0, &c);
        };
        ImU32 tc = off ? kGrey : v.is_default ? IM_COL32(205, 205, 195, 255) : IM_COL32(255, 255, 255, 255);
        center_in(v.value, value_y, fs, tc);
        if (v.note || v.is_default) {
            const char *t = v.note ? v.note : menu_text(UI_MENU_DEFAULT_MARK);
            center_in(t, value_y + fs + 2.f * g_scale, small, v.note ? IM_COL32(220, 170, 100, 255) : kDim);
        }
        if (by_mouse && !off && !is_dd) {
            ImVec2 mpos = ImGui::GetIO().MousePos;
            if (mpos.x >= b0.x && mpos.x <= b1.x && mpos.y >= b0.y && mpos.y <= b1.y)
                step = mpos.x < mid ? -1 : 1;
        }
        value_left = b0.x;
        box0 = b0, box1 = b1;
    }
    if (v.value[0] && !boxed) {
        float vx = right - ImGui::CalcTextSize(v.value).x;
        dl->AddText(ImVec2(vx, ty), off ? kGrey : v.is_default ? IM_COL32(205, 205, 195, 255) : IM_COL32(255, 255, 255, 255),
                    v.value);
        value_left = vx;
    }
    if (!boxed && (v.note || v.is_default)) {   // under the value, right-aligned with it
        const char *t = v.note ? v.note : menu_text(UI_MENU_DEFAULT_MARK);
        float tw = font->CalcTextSizeA(small, FLT_MAX, 0, t).x;
        dl->AddText(font, small, ImVec2(right - tw, ny), v.note ? IM_COL32(220, 170, 100, 255) : kDim, t);
    }
    // the label and its note, clipped before the value. A label with nothing under it sits in the middle of the
    // row; one with a note ("after restart") keeps the top line so the pair stays put.
    const char *note = disabled        ? disabled
                     : off             ? menu_text(UI_MENU_SET_BY_ENV)
                     : m && !m->live ? menu_text(UI_MENU_AFTER_RESTART)
                                     : NULL;
    float label_y = note ? ty : p.y + (h - fs) * 0.5f;
    ImVec4 clip(p.x, p.y, value_left - fs * 0.6f, p.y + h);
    dl->AddText(font, fs, ImVec2(p.x + pad, label_y), off ? kGrey : IM_COL32(240, 236, 224, 255), menu_text(label), NULL, 0,
                &clip);
    if (note) dl->AddText(font, small, ImVec2(p.x + pad, ny), off ? IM_COL32(200, 150, 90, 255) : kDim, note);
    if (popup) {
        g_dd_stamp = ImGui::GetFrameCount();
        dropdown_list(pid, ImRect(box0, box1), *v.dd);
    }
    ImGui::PopID();
    return off ? 0 : step;
}

// ---- writing a setting: at once in memory (live settings follow), to mp4.ini a moment later (opt_save_tick)
static uint64_t g_save_at;   // plat_now_ns deadline of the pending write; 0 none
static bool g_save_logged;

static void apply(const char *key, const char *value) {
    if (*value) {
        cfg_set(key, value);
    } else {   // the automatic choice: the key unset, its line removed from mp4.ini
        const char *k = key;
        cfg_reset(&k, 1);
    }
    opt_save_soon();
}

void opt_save_soon(void) { g_save_at = plat_now_ns() + 400000000ull; }

// Open this frame, or the last: ImGui closes a list on B / Esc while it starts the frame, before any row is drawn.
bool opt_popup_open(void) { return g_dd_stamp >= ImGui::GetFrameCount() - 1; }

int opt_save_tick(int force) {
    if (!g_save_at || (!force && plat_now_ns() < g_save_at)) return g_save_at != 0;
    g_save_at = 0;
    if (!cfg_save() && !g_save_logged) {
        g_save_logged = true;
        rt_log("menu: could not write mp4.ini; the changed settings hold for this session");
    }
    return 0;
}

// ---- rows

bool opt_toggle(const char *key, UiTextId label, UiTextId desc, bool inverted) {
    const CfgMeta *m = cfg_meta(key);
    bool set = cfg_bool(key) != 0, def = m && strcmp(cfg_default(key), "0") != 0;
    bool on = set != inverted;   // what the row shows
    RowView v = {menu_text(on ? UI_MENU_ON : UI_MENU_OFF), set == def, false, false, false, NULL};
    if (!row(key, label, desc, v)) return false;   // any step flips it
    apply(key, set ? "0" : "1");
    return true;
}

bool opt_button(const char *id, UiTextId label, UiTextId desc, const char *value) {
    RowView v = {value ? value : "", false, false, false, false, NULL};
    return row(id, label, desc, v) == 2;   // A or a click; left and right do nothing
}

void opt_group(UiTextId title) {
    ImGui::Dummy(ImVec2(0, 6 * g_scale));
    ImGui::TextColored(ImVec4(0.93f, 0.76f, 0.33f, 1), "%s", menu_text(title));
}

void opt_text(UiTextId text, bool warn) {
    ImGui::PushTextWrapPos(0);
    if (warn) ImGui::TextColored(ImVec4(0.95f, 0.66f, 0.40f, 1), "%s", menu_text(text));
    else ImGui::TextUnformatted(menu_text(text));
    ImGui::PopTextWrapPos();
}

bool opt_choice_list(const char *key, UiTextId label, const char *const *values, const char *const *names, int n,
                     UiTextId desc, int cur, const char *note) {
    const CfgMeta *m = cfg_meta(key);
    const char *now = cfg_value(key);
    if (cur < 0)
        for (int i = 0; i < n; i++)
            if (!strcmp(values[i], now)) cur = i;
    int def = -1;
    for (int i = 0; m && i < n; i++)
        if (!strcmp(values[i], cfg_default(key))) def = i;
    // three or more values: a drop-down (the volume and the other sliders, on / off and two-value choices keep arrows)
    int pick = -1;
    const DropView dd = {names, n, cur, def, &pick};
    RowView v = {cur >= 0 ? names[cur] : now, cur == def, true, n > 0 && (cur < 0 || cur > 0),
                  n > 0 && (cur < 0 || cur < n - 1), note, n >= 3 ? &dd : nullptr};
    int step = row(key, label, desc, v);
    if (pick >= 0 && pick < n) {   // a line of the open list
        if (pick == cur) return false;
        apply(key, values[pick]);
        return true;
    }
    if (!step || n <= 0) return false;
    int nv;
    if (cur < 0) nv = 0;
    else if (step == 2) nv = (cur + 1) % n;               // A / click: the next value, round to the first
    else nv = cur + step < 0 ? 0 : cur + step >= n ? n - 1 : cur + step;   // left / right stop at the ends
    if (nv == cur) return false;
    apply(key, values[nv]);
    pulse_arrow(key, step);
    return true;
}

bool opt_choice(const char *key, UiTextId label, const UiTextId *names, int n, UiTextId desc, const char *note) {
    enum { MAX = 32 };
    const CfgMeta *m = cfg_meta(key);
    const char *values[MAX], *shown[MAX];
    char buf[256];
    int k = 0;
    if (m && !m->def[0]) values[k++] = "";   // the automatic choice
    snprintf(buf, sizeof buf, "%s", m && m->values ? m->values : "");
    for (char *s = buf, *e; *s && k < MAX; s = e) {
        e = strchr(s, '|');
        if (e) *e++ = 0;
        else e = s + strlen(s);
        values[k++] = s;
    }
    if (n > k) n = k;
    for (int i = 0; i < n; i++) shown[i] = menu_text(names[i]);
    return opt_choice_list(key, label, values, shown, n, desc, -1, note);
}

bool opt_slider(const char *key, UiTextId label, float lo, float hi, UiTextId desc, float step, const char *fmt) {
    const CfgMeta *m = cfg_meta(key);
    double v = cfg_double(key), def = m ? strtod(cfg_default(key), NULL) : lo;
    char shown[48];
    snprintf(shown, sizeof shown, fmt, v);
    auto moves = [&](int dir) {
        double n = round(v / step) * step + dir * step;
        if (n < lo) n = lo;
        if (n > hi) n = hi;
        return fabs(n - v) >= step * 0.01;
    };
    RowView rv = {shown, fabs(v - def) < step * 0.01, true, moves(-1), moves(1), NULL};
    int s = row(key, label, desc, rv);
    if (!s) return false;
    int steps = g_held && (hi - lo) > 40 * step ? 10 : 1;   // held: ten steps at a time over a long range
    double n = round(v / step) * step + (s == 2 ? step : s * step * steps);
    if (s == 2 && n > hi + step * 0.01) n = lo;   // A / click past the top goes round; left / right stop at the ends
    n = n < lo ? lo : n > hi ? hi : n;
    if (fabs(n - v) < step * 0.01) return false;
    char out[32];
    if (step >= 1) snprintf(out, sizeof out, "%d", (int)lround(n));
    else snprintf(out, sizeof out, "%g", round(n / step) * step);
    apply(key, out);
    pulse_arrow(key, s);
    return true;
}

// ---- binding rows (the remapping rows of the Controls tab): a label and three cells, each its own nav item

// Text centred (left-aligned when centred is false) in [x0, x1] on a row from y to y + h, at the font size or smaller so
// a long name ("Нажатие правого стика", "Стрелка вправо") fits; under 65 % it is clipped instead.
static void fit_text(ImDrawList *dl, float x0, float x1, float y, float h, ImU32 col, const char *t, bool centred) {
    ImFont *font = ImGui::GetFont();
    float fs = ImGui::GetFontSize(), room = x1 - x0, tw = font->CalcTextSizeA(fs, FLT_MAX, 0, t).x;
    if (tw > room) {
        fs = fmaxf(fs * room / tw, fs * 0.65f);
        tw = font->CalcTextSizeA(fs, FLT_MAX, 0, t).x;
    }
    float x = centred && tw < room ? x0 + (room - tw) * 0.5f : x0;
    ImVec4 clip(x0, y, x1, y + h);
    dl->AddText(font, fs, ImVec2(x, y + (h - fs) * 0.5f), col, t, NULL, 0, &clip);
}

// The label column and the three cells of a binding row of width w.
static void bind_columns(float x, float w, float cx[3], float *cw) {
    float lw = floorf(w * 0.34f), gap = floorf(8 * g_scale);
    *cw = floorf((w - lw - gap * 3) / 3);
    for (int c = 0; c < 3; c++) cx[c] = x + lw + gap + c * (*cw + gap);
}

void opt_bind_header(UiTextId c0, UiTextId c1, UiTextId c2) {
    ImVec2 p = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x, cx[3], cw, fs = ImGui::GetFontSize() * 0.8f;
    bind_columns(p.x, w, cx, &cw);
    const UiTextId cols[3] = {c0, c1, c2};
    ImFont *font = ImGui::GetFont();
    for (int c = 0; c < 3; c++) {
        const char *t = menu_text(cols[c]);
        float tw = font->CalcTextSizeA(fs, FLT_MAX, 0, t).x;
        ImGui::GetWindowDrawList()->AddText(font, fs, ImVec2(cx[c] + (cw - tw) * 0.5f, p.y), kDim, t);
    }
    ImGui::Dummy(ImVec2(w, fs * 1.2f));
}

int opt_bind_row(const char *key, const char *label, UiTextId desc, const char *const cells[3], const bool enabled[3],
                 const char *note) {
    ImGui::PushID(key);
    ImVec2 p = ImGui::GetCursorScreenPos();
    float fs = ImGui::GetFontSize(), w = ImGui::GetContentRegionAvail().x, h = floorf(fs * 1.9f), cx[3], cw;
    bind_columns(p.x, w, cx, &cw);
    ImDrawList *dl = ImGui::GetWindowDrawList();
    float r = 8 * g_scale, pad = 6 * g_scale;
    fit_text(dl, p.x + 16 * g_scale, cx[0] - fs * 0.3f, p.y, h, IM_COL32(240, 236, 224, 255), label, false);
    int result = -1;
    bool row_foc = false, row_hov = false;
    for (int c = 0; c < 3; c++) {
        ImVec2 a(cx[c], p.y), b(cx[c] + cw, p.y + h);
        const char *t = cells[c] && cells[c][0] ? cells[c] : "-";
        if (!enabled[c]) {   // not a nav item: the cursor skips it
            dl->AddRect(a, b, IM_COL32(255, 255, 255, 14), r);
            fit_text(dl, a.x + pad, b.x - pad, a.y, h, kGrey, t, true);
            continue;
        }
        ImGui::SetCursorScreenPos(a);
        ImGui::PushID(c);
        ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0, 0, 0, 0));   // the cell's own border shows the selection
        bool clicked = ImGui::InvisibleButton("##cell", ImVec2(cw, h), ImGuiButtonFlags_EnableNav);
        ImGui::PopStyleColor();
        char id[80];
        snprintf(id, sizeof id, "%s#%d", key, c);
        bool to_key = g_focus_key[0] && !strcmp(id, g_focus_key);
        if (g_take_first || to_key) {
            ImGui::SetFocusID(ImGui::GetItemID(), ImGui::GetCurrentWindow());
            ImGui::SetNavCursorVisible(true);
            if (g_take_first) ImGui::SetScrollY(0);
            else ImGui::ScrollToItem(ImGuiScrollFlags_KeepVisibleEdgeY);
            g_take_first = false;
            if (to_key) g_focus_key[0] = 0;
        }
        bool hov = ImGui::IsItemHovered(), foc = ImGui::IsItemFocused() && ImGui::GetCurrentContext()->NavCursorVisible;
        row_foc |= foc;
        row_hov |= hov;
        if (clicked) result = c;
        if (foc && (ImGui::IsKeyPressed(ImGuiKey_Delete, false) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false) ||
                    ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp, false)))
            result = 10 + c;
        dl->AddRectFilled(a, b, hov || foc ? IM_COL32(255, 255, 255, 22) : IM_COL32(0, 0, 0, 40), r);
        dl->AddRect(a, b, hov || foc ? kGold : IM_COL32(255, 255, 255, 38), r, 0, hov || foc ? 2.0f : 1.0f);
        fit_text(dl, a.x + pad, b.x - pad, a.y, h, IM_COL32(255, 255, 255, 255), t, true);
        ImGui::PopID();
    }
    char k[64];
    snprintf(k, sizeof k, "MP4_%s", key);
    if (row_foc) desc_set(g_focus, desc, k, NULL, NULL);
    if (row_hov) desc_set(g_hover, desc, k, NULL, NULL);
    if (!g_first.text[0]) desc_set(g_first, desc, k, NULL, NULL);
    if (note && (row_foc || row_hov)) {   // e.g. what moved here, after the description
        Desc &d = row_hov ? g_hover : g_focus;
        size_t n = strlen(d.text);
        snprintf(d.text + n, sizeof d.text - n, "\n\n%s", note);
    }
    ImGui::SetCursorScreenPos(p);
    ImGui::Dummy(ImVec2(w, h));
    ImGui::PopID();
    return result;
}
