// Country-Box: the jungle skin of the in-game menu (theme.h).
#include <initializer_list>
#include <math.h>
#include "ui/theme.h"

ImFont *g_title_font;

void theme_plank(ImDrawList *dl, ImVec2 a, ImVec2 b, float s) {
    float r = 9 * s, h = b.y - a.y, w = b.x - a.x;
    dl->AddRectFilled(ImVec2(a.x + 2 * s, a.y + 4 * s), ImVec2(b.x + 2 * s, b.y + 5 * s), IM_COL32(0, 0, 0, 90), r);
    dl->AddRectFilled(a, b, IM_COL32(48, 25, 10, 255), r);                               // outline
    ImVec2 i0(a.x + 3 * s, a.y + 3 * s), i1(b.x - 3 * s, b.y - 3 * s);
    dl->AddRectFilled(i0, i1, IM_COL32(112, 63, 27, 255), r - 2 * s);
    dl->AddLine(ImVec2(i0.x + r, i0.y + s), ImVec2(i1.x - r, i0.y + s), IM_COL32(178, 116, 56, 255), 2.5f * s);
    dl->AddLine(ImVec2(i0.x + r, i1.y - s), ImVec2(i1.x - r, i1.y - s), IM_COL32(70, 37, 15, 255), 3 * s);
    // grain: fixed pseudo-random strokes, so the boards do not shimmer from frame to frame
    int n = (int)(w * h / (2600 * s * s));
    if (n > 140) n = 140;
    for (int i = 0; i < n; i++) {
        float u = fmodf(i * 0.6180340f, 1.0f), v = fmodf(i * 0.7548777f + 0.13f, 1.0f);
        float x = i0.x + 6 * s + u * (w - 20 * s), y = i0.y + 4 * s + v * fmaxf(h - 14 * s, 1);
        float len = fminf((14 + (i % 7) * 9) * s, i1.x - 6 * s - x);
        if (len > 0) dl->AddLine(ImVec2(x, y), ImVec2(x + len, y + ((i % 3) - 1) * s),
                                 i % 4 ? IM_COL32(72, 38, 15, 130) : IM_COL32(190, 130, 70, 90), 1.5f * s);
    }
}

void theme_panel(ImDrawList *dl, ImVec2 a, ImVec2 b, float s) {
    theme_plank(dl, a, b, s);
    float f = 14 * s;
    ImVec2 i0(a.x + f, a.y + f), i1(b.x - f, b.y - f);
    dl->AddRectFilled(ImVec2(i0.x - 3 * s, i0.y - 3 * s), ImVec2(i1.x + 3 * s, i1.y + 3 * s), IM_COL32(40, 22, 8, 255), 12 * s);
    dl->AddRectFilled(i0, i1, IM_COL32(24, 51, 30, 248), 10 * s);
}

static void leaf(ImDrawList *dl, ImVec2 p, float ang, float len, ImU32 col) {
    float cx = cosf(ang), cy = sinf(ang), wd = len * 0.22f;
    auto at = [&](float t, float side) {
        return ImVec2(p.x + cx * len * t - cy * wd * side, p.y + cy * len * t + cx * wd * side);
    };
    dl->PathLineTo(p);
    dl->PathBezierCubicCurveTo(at(0.25f, 1.1f), at(0.65f, 0.9f), at(1, 0));
    dl->PathBezierCubicCurveTo(at(0.65f, -0.9f), at(0.25f, -1.1f), p);
    dl->PathFillConvex(col);
    dl->AddLine(p, at(0.9f, 0), IM_COL32(150, 200, 80, 150), len * 0.018f);
}

void theme_leaves(ImDrawList *dl, ImVec2 at, float angle, float len, int n) {
    dl->PushClipRectFullScreen();
    static const ImU32 g[] = {IM_COL32(38, 92, 32, 255), IM_COL32(62, 128, 38, 255), IM_COL32(88, 152, 44, 255)};
    for (int i = 0; i < n; i++)
        leaf(dl, at, angle + (i - (n - 1) * 0.5f) * 0.52f, len * (1.0f - 0.16f * ((i * 7) % 3)), g[i % 3]);
    dl->PopClipRect();
}

void theme_bananas(ImDrawList *dl, ImVec2 at, float s) {
    for (int i = 2; i >= 0; i--) {
        float dx = i * 17 * s;
        ImVec2 top(at.x + 34 * s, at.y), c1(at.x - 6 * s + dx, at.y + 26 * s), c2(at.x + dx, at.y + 62 * s),
            end(at.x + 34 * s + dx, at.y + 66 * s);
        dl->AddBezierCubic(top, c1, c2, end, IM_COL32(110, 70, 10, 255), 21 * s);
        dl->AddBezierCubic(top, c1, c2, end, IM_COL32(250, 196, 34, 255), 16 * s);
        dl->AddBezierCubic(top, ImVec2(c1.x + 4 * s, c1.y), ImVec2(c2.x + 4 * s, c2.y - 4 * s),
                           ImVec2(end.x - 4 * s, end.y - 4 * s), IM_COL32(255, 228, 110, 255), 4 * s);
        dl->AddCircleFilled(end, 5 * s, IM_COL32(100, 62, 20, 255));
    }
    dl->AddRectFilled(ImVec2(at.x + 27 * s, at.y - 10 * s), ImVec2(at.x + 41 * s, at.y + 6 * s), IM_COL32(96, 108, 28, 255), 3 * s);
}

// Country-Box's own barrel, as in the launcher (launcher/src/art.cpp barrel)
namespace {
constexpr ImU32 kWood = IM_COL32(139, 90, 43, 255);
constexpr ImU32 kWoodDark = IM_COL32(84, 50, 20, 255);
constexpr ImU32 kWoodLight = IM_COL32(184, 128, 70, 255);
constexpr float kPi = 3.14159265f;
static ImU32 alpha(ImU32 c, float a) { return (c & ~IM_COL32_A_MASK) | ((ImU32)(((c >> IM_COL32_A_SHIFT) & 255) * a) << IM_COL32_A_SHIFT); }
static ImU32 mix(ImU32 a, ImU32 b, float t) {
    ImVec4 x = ImGui::ColorConvertU32ToFloat4(a), y = ImGui::ColorConvertU32ToFloat4(b);
    return ImGui::ColorConvertFloat4ToU32(ImVec4(x.x + (y.x - x.x) * t, x.y + (y.y - x.y) * t, x.z + (y.z - x.z) * t, x.w + (y.w - x.w) * t));
}
}

void theme_barrel(ImDrawList *dl, ImVec2 c, float h, ImFont *font, const char *carved) {
    float w = h * 0.8f, hw = w * 0.5f, bulge = w * 0.08f, ry = h * 0.075f;
    float top = c.y - h * 0.5f, bot = c.y + h * 0.5f;
    auto half = [&](float u) { return hw + bulge * sinf(kPi * u); };
    ImVector<ImVec2> pts;
    const int n = 20;
    for (int i = 0; i <= n; i++) {   // left side, top to bottom
        float u = (float)i / n;
        pts.push_back(ImVec2(c.x - half(u), top + h * u));
    }
    for (int i = 1; i < n; i++) {    // bottom rim: the front half of an ellipse, left to right
        float a = kPi - kPi * i / n;
        pts.push_back(ImVec2(c.x + hw * cosf(a), bot + ry * sinf(a)));
    }
    for (int i = n; i >= 0; i--) {   // right side, bottom to top
        float u = (float)i / n;
        pts.push_back(ImVec2(c.x + half(u), top + h * u));
    }
    for (int i = 1; i < n; i++) {    // top rim: the front half of the lid's ellipse, right to left
        float a = kPi * i / n;
        pts.push_back(ImVec2(c.x + hw * cosf(a), top + ry * sinf(a)));
    }
    dl->AddConcavePolyFilled(pts.Data, pts.Size, kWood);
    // Staves
    for (int k = -3; k <= 3; k++) {
        if (!k) continue;
        float f = k / 4.0f;
        ImVec2 prev;
        for (int i = 0; i <= n; i++) {
            float u = (float)i / n;
            ImVec2 p(c.x + f * half(u), top + h * u + ry * sqrtf(fmaxf(0, 1 - f * f)));
            if (i) dl->AddLine(prev, p, alpha(kWoodDark, 0.7f), fmaxf(1, h * 0.012f));
            prev = p;
        }
    }
    // Shading: darker left, a soft highlight right of centre
    ImVector<ImVec2> shade;
    for (int i = 0; i <= n; i++) {
        float u = (float)i / n;
        shade.push_back(ImVec2(c.x - half(u), top + h * u));
    }
    for (int i = n; i >= 0; i--) {
        float u = (float)i / n;
        shade.push_back(ImVec2(c.x - half(u) * 0.55f, top + h * u + ry * 0.8f));
    }
    dl->AddConcavePolyFilled(shade.Data, shade.Size, IM_COL32(0, 0, 0, 50));
    for (int i = 0; i < n; i++) {
        float u = (float)i / n, v = (float)(i + 1) / n;
        ImVec2 q[4] = {ImVec2(c.x + half(u) * 0.18f, top + h * u + ry), ImVec2(c.x + half(u) * 0.42f, top + h * u + ry * 0.9f),
                       ImVec2(c.x + half(v) * 0.42f, top + h * v + ry * 0.9f), ImVec2(c.x + half(v) * 0.18f, top + h * v + ry)};
        if (i > 1 && i < n - 1) dl->AddConvexPolyFilled(q, 4, IM_COL32(255, 230, 190, 22));
    }
    // Hoops
    for (float u : {0.17f, 0.83f}) {
        float y = top + h * u, hh = half(u);
        ImVec2 hp[33];
        for (int i = 0; i <= 32; i++) {
            float a = kPi - kPi * i / 32;
            hp[i] = ImVec2(c.x + (hh + h * 0.006f) * cosf(a), y + ry * sinf(a));
        }
        dl->AddPolyline(hp, 33, IM_COL32(52, 52, 56, 255), 0, h * 0.075f);
        for (int i = 0; i <= 32; i++) hp[i].y -= h * 0.022f;
        dl->AddPolyline(hp + 2, 29, IM_COL32(150, 150, 160, 160), 0, h * 0.012f);
        for (float f : {-0.62f, -0.2f, 0.2f, 0.62f})
            dl->AddCircleFilled(ImVec2(c.x + f * hh, y + ry * sqrtf(1 - f * f)), h * 0.014f, IM_COL32(190, 190, 200, 255));
    }
    // Lid
    dl->AddEllipseFilled(ImVec2(c.x, top), ImVec2(hw, ry), kWoodDark, 0, 48);
    dl->AddEllipseFilled(ImVec2(c.x, top + ry * 0.12f), ImVec2(hw * 0.86f, ry * 0.7f), mix(kWood, kWoodDark, 0.3f), 0, 48);
    // Carved letters: a light lower edge, the dark cut over it
    if (font && carved) {
        float fs = h * 0.4f;
        ImVec2 ts = font->CalcTextSizeA(fs, 1e9f, 0, carved);
        ImVec2 p(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f + h * 0.03f);
        dl->AddText(font, fs, ImVec2(p.x + h * 0.012f, p.y + h * 0.016f), alpha(kWoodLight, 0.95f), carved);
        dl->AddText(font, fs, p, IM_COL32(58, 32, 12, 255), carved);
    }
}

void theme_restart_icon(ImDrawList *dl, ImVec2 c, float r, ImU32 col) {
    dl->PathArcTo(c, r, 0.35f, 5.5f, 24);
    dl->PathStroke(col, 0, r * 0.32f);
    ImVec2 e(c.x + cosf(5.5f) * r, c.y + sinf(5.5f) * r);
    dl->AddTriangleFilled(ImVec2(e.x + r * 0.55f, e.y - r * 0.45f), ImVec2(e.x + r * 0.35f, e.y + r * 0.6f),
                          ImVec2(e.x - r * 0.55f, e.y + r * 0.1f), col);
}

void theme_shoulder(ImDrawList *dl, ImVec2 a, ImVec2 size, const char *text, bool hot, float s) {
    ImVec2 b(a.x + size.x, a.y + size.y), ts = ImGui::CalcTextSize(text);
    float r = size.y * 0.42f;
    dl->AddRectFilled(a, b, IM_COL32(48, 25, 10, 255), r);
    dl->AddRectFilled(ImVec2(a.x + 3 * s, a.y + 3 * s), ImVec2(b.x - 3 * s, b.y - 3 * s),
                      hot ? IM_COL32(255, 196, 45, 255) : IM_COL32(226, 214, 184, 255), r - 3 * s);
    dl->AddText(ImVec2(a.x + (size.x - ts.x) * 0.5f, a.y + (size.y - ts.y) * 0.5f), IM_COL32(48, 28, 12, 255), text);
}

float theme_hint_width(const char *text, float s) { return 52 * s + ImGui::CalcTextSize(text).x; }

float theme_hint(ImDrawList *dl, ImVec2 at, const char *button, const char *text, bool gold, float s) {
    float fs = ImGui::GetFontSize(), r = 19 * s;
    ImVec2 c(at.x + r, at.y);
    dl->AddCircleFilled(c, r, IM_COL32(48, 25, 10, 255));
    dl->AddCircleFilled(c, r - 3 * s, gold ? IM_COL32(250, 190, 40, 255) : IM_COL32(226, 214, 184, 255));
    ImVec2 ts = ImGui::CalcTextSize(button);
    dl->AddText(ImVec2(c.x - ts.x * 0.5f, c.y - ts.y * 0.5f), IM_COL32(48, 28, 12, 255), button);
    dl->AddText(ImVec2(at.x + 52 * s, at.y - fs * 0.5f), gold ? IM_COL32(255, 208, 70, 255) : IM_COL32(246, 232, 200, 255), text);
    return theme_hint_width(text, s);
}
