// Country-Box launcher: the launcher's language (i18n.h).
#include "i18n.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <unordered_map>

#include "glyphs.h"

// i18n_data.cpp: the translations. One entry per English text; t[] follows kCodes.
struct I18nEntry {
    const char *en;
    const char *t[11];
};
extern const I18nEntry kI18nEntries[];
extern const size_t kI18nCount;

namespace i18n {

static const char *const kCodes[11] = {"ru", "de", "es", "fr", "it", "ja", "pt-BR", "nl", "ko", "zh-Hans", "zh-Hant"};
static const Language kAll[] = {
    {"en", "English", "English"},   {"ru", "Русский", "Russian"},   {"de", "Deutsch", "German"},
    {"es", "Español", "Spanish"},   {"fr", "Français", "French"},   {"it", "Italiano", "Italian"},
    {"ja", "日本語", "Japanese"},    {"pt-BR", "Português (Brasil)", "Portuguese (Brazil)"},
    {"nl", "Nederlands", "Dutch"},  {"ko", "한국어", "Korean"},      {"zh-Hans", "简体中文", "Chinese (Simplified)"},
    {"zh-Hant", "繁體中文", "Chinese (Traditional)"},
};

static std::string g_choice = "auto", g_active = "en";
static int g_generation = 0, g_index = -1;   // g_index: the column of kCodes in use, -1 for English

static std::string lower(std::string s) {
    for (char &c : s) c = (char)tolower((unsigned char)c);
    return s;
}

std::string system_language() {
    int n = 0;
    SDL_Locale **loc = SDL_GetPreferredLocales(&n);
    std::string out;
    if (loc && n > 0 && loc[0] && loc[0]->language) {
        out = lower(loc[0]->language);
        if (loc[0]->country && *loc[0]->country) out += std::string("-") + loc[0]->country;
    }
    SDL_free(loc);
    if (!out.empty()) return out;
    for (const char *name : {"LC_ALL", "LC_MESSAGES", "LANGUAGE", "LANG"}) {   // the same as the system tells, by hand
        const char *v = getenv(name);
        if (!v || !*v) continue;
        std::string s(v, strcspn(v, ":.@"));
        if (s == "C" || s == "POSIX") continue;
        for (char &c : s)
            if (c == '_') c = '-';
        return s;
    }
    return "";
}

static std::string base_of(const std::string &tag) { return lower(tag.substr(0, tag.find_first_of("-_"))); }

static bool traditional(const std::string &tag) {
    std::string l = lower(tag);
    return l.find("hant") != std::string::npos || l.find("-tw") != std::string::npos || l.find("-hk") != std::string::npos ||
           l.find("-mo") != std::string::npos;
}

// The launcher language for a system language tag: "pt" is the Brazilian one (the launcher has no other), "zh" is
// Traditional for Taiwan, Hong Kong and Macau and Simplified otherwise.
static std::string code_for_system(const std::string &tag) {
    std::string base = base_of(tag);
    if (base == "pt") return "pt-BR";
    if (base == "zh") return traditional(tag) ? "zh-Hant" : "zh-Hans";
    return base;
}

static bool supported(const std::string &code) {
    for (const Language &l : kAll)
        if (code == l.code) return true;
    return false;
}

static void resolve() {
    std::string want = g_choice == "auto" ? code_for_system(system_language()) : g_choice;
    g_active = supported(want) ? want : "en";
    g_index = -1;
    for (int i = 0; i < 11; i++)
        if (g_active == kCodes[i]) g_index = i;
    // The font for Han characters: the launcher's language when it is one of the four, else the system's (so the
    // language names read right for a Chinese player in English), else Japanese.
    std::string han = g_active, sys = code_for_system(system_language());
    if (han != "ja" && han != "ko" && han != "zh-Hans" && han != "zh-Hant") han = sys == "ko" || sys == "zh-Hans" || sys == "zh-Hant" ? sys : "ja";
    glyphs_set_cjk_language(han.c_str());
}

static std::string g_file, g_from_env, g_last_seen;   // the shared file, CB_LAUNCHER_LANG, the file's text last read or written

static std::string read_choice() {
    std::ifstream f(g_file, std::ios::binary);
    std::string t((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    while (!t.empty() && (t.back() == '\n' || t.back() == '\r' || t.back() == ' ')) t.pop_back();
    return t;
}

static void write_choice(const std::string &c) {
    if (g_file.empty()) return;
    std::ofstream f(g_file, std::ios::binary | std::ios::trunc);
    f << c;
    g_last_seen = c;
}

void init(const std::string &home, const std::string &legacy_choice) {
    g_file = (std::filesystem::path(home) / "language").string();
#ifdef _WIN32
    _putenv_s("CB_LANGUAGE_FILE", g_file.c_str());
#else
    setenv("CB_LANGUAGE_FILE", g_file.c_str(), 1);   // the games started from here read and write it too
#endif
    const char *env = getenv("CB_LAUNCHER_LANG");
    g_from_env = env && *env ? env : "";
    std::string saved = read_choice();
    if (saved.empty()) saved = legacy_choice;   // an earlier version kept it in update.ini
    g_last_seen = saved;
    g_choice = !g_from_env.empty() ? g_from_env : saved;
    if (g_choice != "auto" && !supported(g_choice)) g_choice = "auto";
    resolve();
    g_generation++;
}

void select(const std::string &c) {
    g_choice = c != "auto" && supported(c) ? c : "auto";
    resolve();
    g_generation++;
    write_choice(g_choice);
}

void poll() {
    static std::chrono::steady_clock::time_point last;
    auto now = std::chrono::steady_clock::now();
    if (g_file.empty() || now - last < std::chrono::seconds(1)) return;
    last = now;
    std::string t = read_choice();
    if (t.empty() || t == g_last_seen) return;
    g_last_seen = t;
    if (!g_from_env.empty() || t == g_choice) return;
    g_choice = t != "auto" && supported(t) ? t : "auto";   // a game's F1 menu changed it
    resolve();
    g_generation++;
}

const std::string &choice() { return g_choice; }
const std::string &active() { return g_active; }
int generation() { return g_generation; }

const char *tr(const char *english) {
    if (g_index < 0 || !english) return english;
    static std::unordered_map<std::string, const I18nEntry *> map;
    if (map.empty())
        for (size_t i = 0; i < kI18nCount; i++) map[kI18nEntries[i].en] = &kI18nEntries[i];
    auto it = map.find(english);
    const char *t = it == map.end() ? nullptr : it->second->t[g_index];
    return t && *t ? t : english;
}
std::string tr(const std::string &english) { return tr(english.c_str()); }
std::string trf(const char *english, std::initializer_list<std::string> args) {
    std::string t = tr(english), out;
    auto it = args.begin();
    for (size_t i = 0; i < t.size(); i++) {
        if (t[i] == '{' && i + 1 < t.size() && t[i + 1] == '}') {
            if (it != args.end()) out += *it++;
            i++;
        } else
            out += t[i];
    }
    return out;
}

// "Language" in the languages a player may have the system in. A word needs glyphs the launcher has: Latin and
// Cyrillic always, Japanese, Korean and Chinese through the system font (cjk_fonts()).
static const struct { const char *lang, *word; } kLanguageWord[] = {
    {"en", "Language"}, {"ru", "Язык"},     {"de", "Sprache"}, {"es", "Idioma"},  {"fr", "Langue"},   {"it", "Lingua"},
    {"pt", "Língua"},   {"nl", "Taal"},     {"pl", "Język"},   {"tr", "Dil"},     {"sv", "Språk"},    {"da", "Sprog"},
    {"nb", "Språk"},    {"no", "Språk"},    {"nn", "Språk"},   {"fi", "Kieli"},   {"cs", "Jazyk"},    {"sk", "Jazyk"},
    {"uk", "Мова"},     {"hu", "Nyelv"},    {"ro", "Limbă"},   {"id", "Bahasa"},  {"ms", "Bahasa"},   {"ca", "Llengua"},
    {"ja", "言語"},     {"ko", "언어"},     {"zh-Hans", "语言"}, {"zh-Hant", "語言"},
};

static const char *language_word(const std::string &sys) {
    std::string base = base_of(sys), key = base == "zh" ? (traditional(sys) ? "zh-Hant" : "zh-Hans") : base;
    for (const auto &w : kLanguageWord)
        if (key == w.lang) return w.word;
    return "Language";
}

std::string tab_label() {
    std::string word = language_word(system_language());
    return word == "Language" ? word : word + " (Language)";
}

// The languages each game has, as the launcher's codes (the Switch versions' own lists).
static bool game_has(const std::string &game_id, const std::string &code) {
    static const char *const kBoth[] = {"en", "ja", "fr", "de", "it", "es"};
    for (const char *g : kBoth)
        if (code == g) return true;
    if (game_id != "dkcrhd") return false;
    for (const char *g : {"pt-BR", "nl", "ko", "zh-Hans", "zh-Hant"})
        if (code == g) return true;
    return false;
}

GameSupport game_support(const std::string &c) {
    bool a = game_has("dkcrhd", c), b = game_has("dkctf", c);
    return a && b ? GameSupport::All : a || b ? GameSupport::Some : GameSupport::None;
}

std::vector<Language> languages() {
    std::vector<Language> out;
    for (const Language &l : kAll) out.push_back(l);
    return out;
}

}   // namespace i18n
