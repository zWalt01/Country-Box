#include "glyphs.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <vector>

#include "imgui_internal.h"   // ImTextCharFromUtf8

const ImWchar kBaseRanges[] = {0x0020, 0x00FF, 0x0100, 0x017F, 0x0400, 0x04FF, 0x2010, 0x2027, 0x2190, 0x2193, 0};

namespace {

std::set<unsigned> g_wanted;
// Bounds the font texture and the memory. A screen shows far fewer; when full, the set starts again from what is shown.
const size_t kMaxWanted = 1000;
bool g_changed = false;
std::string g_cjk_language = "ja";

enum Script { Han = 1, Hangul = 2, Other = 4 };

int script_of(unsigned c) {
    if ((c >= 0x1100 && c <= 0x11FF) || (c >= 0x3130 && c <= 0x318F) || (c >= 0xAC00 && c <= 0xD7AF)) return Hangul;
    if ((c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xF900 && c <= 0xFAFF) || (c >= 0xFF00 && c <= 0xFFEF) || c >= 0x20000) return Han;
    return Other;
}

// In order of preference: the first font that has a character supplies it.
struct SystemFont { const char *file; int scripts; };
#ifdef _WIN32
const SystemFont kFonts[] = {
    {"YuGothM.ttc", Han}, {"meiryo.ttc", Han}, {"msgothic.ttc", Han},   // Japanese
    {"msyh.ttc", Han}, {"simsun.ttc", Han}, {"msjh.ttc", Han},          // Chinese
    {"malgun.ttf", Hangul},
    {"segoeui.ttf", Other}, {"tahoma.ttf", Other}, {"arial.ttf", Other}, {"LeelawUI.ttf", Other}, {"seguisym.ttf", Other}, {"seguiemj.ttf", Other},
};
#else
const SystemFont kFonts[] = {
    {"/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", Han | Hangul},      // Debian, Ubuntu
    {"/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc", Han | Hangul},           // Arch, SteamOS
    {"/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc", Han | Hangul},    // Fedora
    {"/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf", Han | Hangul},
    {"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", Other},
    {"/usr/share/fonts/TTF/DejaVuSans.ttf", Other},
};
#endif

// A font file's bytes, read once; empty if this system doesn't have it.
const std::vector<char> &font_bytes(const std::string &file) {
    static std::map<std::string, std::vector<char>> cache;
    auto found = cache.find(file);
    if (found != cache.end()) return found->second;
    std::string path = file;
#ifdef _WIN32
    const char *windir = getenv("WINDIR");
    path = std::string(windir ? windir : "C:\\Windows") + "\\Fonts\\" + file;
#endif
    std::vector<char> &data = cache[file];
    if (FILE *f = fopen(path.c_str(), "rb")) {
        char buf[65536];
        for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) data.insert(data.end(), buf, buf + n);
        fclose(f);
    }
    return data;
}

}  // namespace

void glyphs_want(const char *s) {
    while (*s) {
        unsigned c = 0;
        s += ImTextCharFromUtf8(&c, s, nullptr);
        if (c < 0x180 || c > IM_UNICODE_CODEPOINT_MAX) continue;
        bool base = false;
        for (const ImWchar *r = kBaseRanges; *r && !base; r += 2) base = c >= r[0] && c <= r[1];
        if (base || g_wanted.count(c)) continue;
        if (g_wanted.size() >= kMaxWanted) g_wanted.clear();
        g_wanted.insert(c);
        g_changed = true;
    }
}

bool glyphs_changed() {
    bool changed = g_changed;
    g_changed = false;
    return changed;
}

void glyphs_merge(float px, const void *builtin, int builtin_size) {
    if (g_wanted.empty()) return;
    // the atlas keeps this pointer until it is built; the set only changes between builds' frames
    static ImVector<ImWchar> ranges;
    ranges.resize(0);
    int scripts = 0;
    for (unsigned c : g_wanted) {
        ranges.push_back((ImWchar)c);
        ranges.push_back((ImWchar)c);
        scripts |= script_of(c);
    }
    ranges.push_back(0);
    ImGuiIO &io = ImGui::GetIO();
    ImFontConfig c;
    c.MergeMode = true;
    c.FontDataOwnedByAtlas = false;
    c.OversampleH = 1;
    c.PixelSnapH = true;
    io.Fonts->AddFontFromMemoryTTF((void *)builtin, builtin_size, px, &c, ranges.Data);
    if (scripts & (Han | Hangul))   // the launcher's own text, in the shapes of its language
        for (int i = 0; i < kEmbeddedCjkCount; i++)
            if (g_cjk_language == kEmbeddedCjk[i].lang)
                io.Fonts->AddFontFromMemoryTTF((void *)kEmbeddedCjk[i].data, (int)kEmbeddedCjk[i].size, px, &c, ranges.Data);
    for (const SystemFont &sf : kFonts) {
        if (!(sf.scripts & scripts)) continue;
        const std::vector<char> &data = font_bytes(sf.file);
        if (!data.empty()) io.Fonts->AddFontFromMemoryTTF((void *)data.data(), (int)data.size(), px, &c, ranges.Data);
    }
}

void glyphs_set_cjk_language(const char *code) {
    if (g_cjk_language == code) return;
    g_cjk_language = code;
    g_changed = true;   // the fonts are made again with the other one first
}
