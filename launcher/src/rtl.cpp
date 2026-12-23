#include "rtl.h"

#include <algorithm>
#include <vector>

namespace {

// Arabic letter -> isolated, final, initial, medial presentation form (from the Unicode character database)
struct Forms { char32_t letter, form[4]; };
const Forms kForms[] = {
    {0x0621, {0xFE80, 0, 0, 0}}, {0x0622, {0xFE81, 0xFE82, 0, 0}},
    {0x0623, {0xFE83, 0xFE84, 0, 0}}, {0x0624, {0xFE85, 0xFE86, 0, 0}},
    {0x0625, {0xFE87, 0xFE88, 0, 0}}, {0x0626, {0xFE89, 0xFE8A, 0xFE8B, 0xFE8C}},
    {0x0627, {0xFE8D, 0xFE8E, 0, 0}}, {0x0628, {0xFE8F, 0xFE90, 0xFE91, 0xFE92}},
    {0x0629, {0xFE93, 0xFE94, 0, 0}}, {0x062A, {0xFE95, 0xFE96, 0xFE97, 0xFE98}},
    {0x062B, {0xFE99, 0xFE9A, 0xFE9B, 0xFE9C}}, {0x062C, {0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0}},
    {0x062D, {0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4}}, {0x062E, {0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8}},
    {0x062F, {0xFEA9, 0xFEAA, 0, 0}}, {0x0630, {0xFEAB, 0xFEAC, 0, 0}},
    {0x0631, {0xFEAD, 0xFEAE, 0, 0}}, {0x0632, {0xFEAF, 0xFEB0, 0, 0}},
    {0x0633, {0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4}}, {0x0634, {0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8}},
    {0x0635, {0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC}}, {0x0636, {0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0}},
    {0x0637, {0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4}}, {0x0638, {0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8}},
    {0x0639, {0xFEC9, 0xFECA, 0xFECB, 0xFECC}}, {0x063A, {0xFECD, 0xFECE, 0xFECF, 0xFED0}},
    {0x0641, {0xFED1, 0xFED2, 0xFED3, 0xFED4}}, {0x0642, {0xFED5, 0xFED6, 0xFED7, 0xFED8}},
    {0x0643, {0xFED9, 0xFEDA, 0xFEDB, 0xFEDC}}, {0x0644, {0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0}},
    {0x0645, {0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4}}, {0x0646, {0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8}},
    {0x0647, {0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC}}, {0x0648, {0xFEED, 0xFEEE, 0, 0}},
    {0x0649, {0xFEEF, 0xFEF0, 0xFBE8, 0xFBE9}}, {0x064A, {0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4}},
    {0x0671, {0xFB50, 0xFB51, 0, 0}}, {0x0677, {0xFBDD, 0, 0, 0}},
    {0x0679, {0xFB66, 0xFB67, 0xFB68, 0xFB69}}, {0x067A, {0xFB5E, 0xFB5F, 0xFB60, 0xFB61}},
    {0x067B, {0xFB52, 0xFB53, 0xFB54, 0xFB55}}, {0x067E, {0xFB56, 0xFB57, 0xFB58, 0xFB59}},
    {0x067F, {0xFB62, 0xFB63, 0xFB64, 0xFB65}}, {0x0680, {0xFB5A, 0xFB5B, 0xFB5C, 0xFB5D}},
    {0x0683, {0xFB76, 0xFB77, 0xFB78, 0xFB79}}, {0x0684, {0xFB72, 0xFB73, 0xFB74, 0xFB75}},
    {0x0686, {0xFB7A, 0xFB7B, 0xFB7C, 0xFB7D}}, {0x0687, {0xFB7E, 0xFB7F, 0xFB80, 0xFB81}},
    {0x0688, {0xFB88, 0xFB89, 0, 0}}, {0x068C, {0xFB84, 0xFB85, 0, 0}},
    {0x068D, {0xFB82, 0xFB83, 0, 0}}, {0x068E, {0xFB86, 0xFB87, 0, 0}},
    {0x0691, {0xFB8C, 0xFB8D, 0, 0}}, {0x0698, {0xFB8A, 0xFB8B, 0, 0}},
    {0x06A4, {0xFB6A, 0xFB6B, 0xFB6C, 0xFB6D}}, {0x06A6, {0xFB6E, 0xFB6F, 0xFB70, 0xFB71}},
    {0x06A9, {0xFB8E, 0xFB8F, 0xFB90, 0xFB91}}, {0x06AD, {0xFBD3, 0xFBD4, 0xFBD5, 0xFBD6}},
    {0x06AF, {0xFB92, 0xFB93, 0xFB94, 0xFB95}}, {0x06B1, {0xFB9A, 0xFB9B, 0xFB9C, 0xFB9D}},
    {0x06B3, {0xFB96, 0xFB97, 0xFB98, 0xFB99}}, {0x06BA, {0xFB9E, 0xFB9F, 0, 0}},
    {0x06BB, {0xFBA0, 0xFBA1, 0xFBA2, 0xFBA3}}, {0x06BE, {0xFBAA, 0xFBAB, 0xFBAC, 0xFBAD}},
    {0x06C0, {0xFBA4, 0xFBA5, 0, 0}}, {0x06C1, {0xFBA6, 0xFBA7, 0xFBA8, 0xFBA9}},
    {0x06C5, {0xFBE0, 0xFBE1, 0, 0}}, {0x06C6, {0xFBD9, 0xFBDA, 0, 0}},
    {0x06C7, {0xFBD7, 0xFBD8, 0, 0}}, {0x06C8, {0xFBDB, 0xFBDC, 0, 0}},
    {0x06C9, {0xFBE2, 0xFBE3, 0, 0}}, {0x06CB, {0xFBDE, 0xFBDF, 0, 0}},
    {0x06CC, {0xFBFC, 0xFBFD, 0xFBFE, 0xFBFF}}, {0x06D0, {0xFBE4, 0xFBE5, 0xFBE6, 0xFBE7}},
    {0x06D2, {0xFBAE, 0xFBAF, 0, 0}}, {0x06D3, {0xFBB0, 0xFBB1, 0, 0}},
};

std::u32string decode(const std::string &s) {
    std::u32string out;
    for (size_t i = 0; i < s.size();) {
        unsigned char b = s[i];
        int n = b < 0x80 ? 0 : (b & 0xE0) == 0xC0 ? 1 : (b & 0xF0) == 0xE0 ? 2 : (b & 0xF8) == 0xF0 ? 3 : -1;
        char32_t c = n <= 0 ? b : b & (0x3F >> n);
        i++;
        for (int k = 0; k < n && i < s.size() && (s[i] & 0xC0) == 0x80; k++) c = (c << 6) | (s[i++] & 0x3F);
        out += n < 0 ? 0xFFFD : c;
    }
    return out;
}

std::string encode(const std::u32string &s) {
    std::string out;
    for (char32_t c : s) {
        if (c < 0x80) out += (char)c;
        else if (c < 0x800) out += (char)(0xC0 | c >> 6), out += (char)(0x80 | (c & 0x3F));
        else if (c < 0x10000) out += (char)(0xE0 | c >> 12), out += (char)(0x80 | (c >> 6 & 0x3F)), out += (char)(0x80 | (c & 0x3F));
        else out += (char)(0xF0 | c >> 18), out += (char)(0x80 | (c >> 12 & 0x3F)), out += (char)(0x80 | (c >> 6 & 0x3F)),
             out += (char)(0x80 | (c & 0x3F));
    }
    return out;
}

bool in(char32_t c, char32_t a, char32_t b) { return c >= a && c <= b; }

bool mark(char32_t c) {   // combining marks: they take their letter's direction and don't break joining
    return in(c, 0x0300, 0x036F) || in(c, 0x0591, 0x05BD) || c == 0x05BF || in(c, 0x05C1, 0x05C2) || in(c, 0x05C4, 0x05C5) ||
           c == 0x05C7 || in(c, 0x0610, 0x061A) || in(c, 0x064B, 0x065F) || c == 0x0670 || in(c, 0x06D6, 0x06DC) ||
           in(c, 0x06DF, 0x06E4) || in(c, 0x06E7, 0x06E8) || in(c, 0x06EA, 0x06ED) || in(c, 0x08D3, 0x08E1) ||
           in(c, 0x08E3, 0x08FF) || c == 0xFB1E;
}

enum Type { L, R, AL, EN, AN, ES, ET, CS, NSM, ON, WS };

Type type_of(char32_t c) {
    if (mark(c)) return NSM;
    if (c == ' ' || c == '\t') return WS;
    if (in(c, '0', '9') || in(c, 0x06F0, 0x06F9)) return EN;
    if (in(c, 0x0660, 0x0669) || in(c, 0x066B, 0x066C) || in(c, 0x0600, 0x0605)) return AN;
    if (c == '+' || c == '-') return ES;
    if (c == '#' || c == '$' || c == '%' || in(c, 0x00A2, 0x00A5) || c == 0x00B0 || c == 0x066A || c == 0x20AC) return ET;
    if (c == ',' || c == '.' || c == ':' || c == 0x060C || c == 0x00A0) return CS;
    if (in(c, 0x0590, 0x05FF) || in(c, 0x07C0, 0x085F) || in(c, 0xFB1D, 0xFB4F)) return R;
    if (in(c, 0x0600, 0x06FF) || in(c, 0x0750, 0x077F) || in(c, 0x08A0, 0x08FF) || in(c, 0xFB50, 0xFDFF) || in(c, 0xFE70, 0xFEFC))
        return AL;
    if (c < 0x80) return in(c | 32, 'a', 'z') ? L : ON;
    if (in(c, 0x00A1, 0x00BF) || c == 0x00D7 || c == 0x00F7 || in(c, 0x2010, 0x2027) || in(c, 0x2030, 0x205E) ||
        in(c, 0x2190, 0x2BFF) || in(c, 0x3001, 0x3004) || in(c, 0x3008, 0x3020) || in(c, 0x1F000, 0x1FAFF))
        return ON;
    return L;
}

char32_t mirrored(char32_t c) {
    const char32_t pairs[] = U"()[]{}<>\u00AB\u00BB\u2039\u203A";
    for (int i = 0; pairs[i]; i++)
        if (pairs[i] == c) return pairs[i ^ 1];
    return c;
}

// The implicit rules of the Unicode Bidirectional Algorithm (UAX #9) for a left-to-right paragraph.
std::u32string reorder(const std::u32string &s) {
    int n = (int)s.size();
    std::vector<Type> t(n);
    for (int i = 0; i < n; i++) t[i] = type_of(s[i]);
    const std::vector<Type> original = t;

    Type prev = L, strong = L;
    for (int i = 0; i < n; i++) {   // W1-W3
        if (t[i] == NSM) t[i] = prev;
        prev = t[i];
        if (t[i] == EN && strong == AL) t[i] = AN;
        if (t[i] == L || t[i] == R || t[i] == AL) strong = t[i];
    }
    for (Type &x : t)
        if (x == AL) x = R;
    for (int i = 1; i + 1 < n; i++) {   // W4
        if (t[i] == ES && t[i - 1] == EN && t[i + 1] == EN) t[i] = EN;
        if (t[i] == CS && t[i - 1] == t[i + 1] && (t[i - 1] == EN || t[i - 1] == AN)) t[i] = t[i - 1];
    }
    for (int i = 0; i < n; i++) {   // W5
        if (t[i] != ET) continue;
        int j = i;
        while (j < n && t[j] == ET) j++;
        if ((i > 0 && t[i - 1] == EN) || (j < n && t[j] == EN)) std::fill(t.begin() + i, t.begin() + j, EN);
        i = j - 1;
    }
    strong = L;
    for (Type &x : t) {   // W6, W7
        if (x == ES || x == ET || x == CS || x == WS) x = ON;
        if (x == L || x == R) strong = x;
        if (x == EN && strong == L) x = L;
    }

    auto dir = [](Type x) { return x == L ? L : x == ON ? ON : R; };   // numbers count as R
    std::vector<std::pair<int, int>> pairs;   // N0: bracket pairs
    std::vector<std::pair<char32_t, int>> open;
    for (int i = 0; i < n; i++) {
        if (t[i] != ON) continue;
        if (s[i] == '(' || s[i] == '[' || s[i] == '{') {
            if (open.size() == 63) break;
            open.push_back({mirrored(s[i]), i});
        } else
            for (int k = (int)open.size() - 1; k >= 0; k--)
                if (open[k].first == s[i]) {
                    pairs.push_back({open[k].second, i});
                    open.resize(k);
                    break;
                }
    }
    std::sort(pairs.begin(), pairs.end());
    for (auto &p : pairs) {
        bool has_l = false, has_r = false;
        for (int i = p.first + 1; i < p.second; i++) has_l |= dir(t[i]) == L, has_r |= dir(t[i]) == R;
        if (!has_l && !has_r) continue;
        Type set = L;
        if (!has_l) {
            for (int i = p.first - 1; i >= 0; i--)
                if (dir(t[i]) != ON) {
                    set = dir(t[i]);
                    break;
                }
        }
        for (int at : {p.first, p.second}) {
            t[at] = set;
            for (int i = at + 1; i < n && original[i] == NSM; i++) t[i] = set;
        }
    }
    for (int i = 0; i < n; i++) {   // N1, N2
        if (t[i] != ON) continue;
        int j = i;
        while (j < n && t[j] == ON) j++;
        Type before = i > 0 ? dir(t[i - 1]) : L, after = j < n ? dir(t[j]) : L;
        std::fill(t.begin() + i, t.begin() + j, before == after ? before : L);
        i = j - 1;
    }

    std::vector<int> level(n);
    for (int i = 0; i < n; i++) level[i] = t[i] == R ? 1 : t[i] == L ? 0 : 2;   // I1
    for (int i = n - 1; i >= 0 && original[i] == WS; i--) level[i] = 0;         // L1

    std::u32string out = s;
    for (int i = 0; i < n; i++)
        if (level[i] & 1) out[i] = mirrored(out[i]);   // L4
    for (int lv = 2; lv >= 1; lv--)                     // L2
        for (int i = 0; i < n; i++) {
            if (level[i] < lv) continue;
            int j = i;
            while (j < n && level[j] >= lv) j++;
            std::reverse(out.begin() + i, out.begin() + j);
            std::reverse(level.begin() + i, level.begin() + j);
            i = j - 1;
        }
    for (int i = 0; i < n; i++) {   // L3: a reversed letter's marks go back after it
        int j = i;
        while (j < n && (level[j] & 1) && mark(out[j])) j++;
        if (j > i && j < n && (level[j] & 1)) std::rotate(out.begin() + i, out.begin() + j, out.begin() + j + 1);
        i = j;
    }
    return out;
}

const Forms *forms_of(char32_t c) {
    auto it = std::lower_bound(std::begin(kForms), std::end(kForms), c, [](const Forms &f, char32_t v) { return f.letter < v; });
    return it != std::end(kForms) && it->letter == c ? it : nullptr;
}

bool causes_joining(char32_t c) { return c == 0x0640 || c == 0x200D; }
bool joins_next(char32_t c) { const Forms *f = forms_of(c); return causes_joining(c) || (f && f->form[2]); }
bool joins_prev(char32_t c) { const Forms *f = forms_of(c); return causes_joining(c) || (f && f->form[1]); }

}  // namespace

bool rtl_needed(const std::string &s) {
    for (unsigned char b : s)
        if (b >= 0xD6) {   // no right-to-left character starts with a lower byte
            for (char32_t c : decode(s))
                if (type_of(c) == R || type_of(c) == AL || type_of(c) == AN) return true;
            return false;
        }
    return false;
}

std::string rtl_shape(const std::string &s) {
    std::u32string in_ = decode(s), out;
    int n = (int)in_.size();
    auto next_of = [&](int i) {
        for (i++; i < n && mark(in_[i]); i++) {}
        return i;
    };
    char32_t prev = 0;   // the last character that isn't a mark, as typed
    for (int i = 0; i < n; i++) {
        char32_t c = in_[i];
        if (mark(c)) {
            out += c;
            continue;
        }
        const Forms *f = forms_of(c);
        int j = next_of(i);
        bool before = prev && joins_next(prev) && joins_prev(c);
        if (c == 0x0644 && j < n) {   // lam + alef is one ligature
            char32_t a = in_[j], lig = a == 0x0622 ? 0xFEF5 : a == 0x0623 ? 0xFEF7 : a == 0x0625 ? 0xFEF9 : a == 0x0627 ? 0xFEFB : 0;
            if (lig) {
                out += lig + (before ? 1 : 0);
                out.append(in_, i + 1, j - i - 1);   // marks between the two
                prev = a;
                i = j;
                continue;
            }
        }
        bool after = j < n && joins_next(c) && joins_prev(in_[j]);
        char32_t shaped = f ? f->form[before && after ? 3 : before ? 1 : after ? 2 : 0] : 0;
        out += shaped ? shaped : c;
        prev = c;
    }
    return encode(out);
}

std::string rtl_reorder(const std::string &line) {
    std::u32string s = decode(line), out;
    size_t from = 0;
    for (size_t i = 0; i <= s.size(); i++) {
        if (i < s.size() && s[i] != '/' && s[i] != '\\') continue;
        out += reorder(s.substr(from, i - from));
        if (i < s.size()) out += s[i];
        from = i + 1;
    }
    return encode(out);
}
