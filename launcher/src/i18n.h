// Country-Box launcher: the launcher's language. Every text the launcher draws is written in English in the code; tr()
// gives the one for the language in use (the table is i18n_data.cpp, keyed by the English text), and an English text
// with no translation is shown as it is. The languages are the ones the games have (Japanese, French, German,
// Italian, Spanish and English), the ones only Returns HD has (Brazilian Portuguese, Dutch, Korean and Chinese), and
// Russian, which the games' F1 menu has had from the start.
#pragma once
#include <initializer_list>
#include <string>
#include <vector>

namespace i18n {

struct Language {
    const char *code;      // "ru"
    const char *native;    // "Русский"
    const char *english;   // "Russian"
};

// The languages the launcher can be in, English first. Japanese is left out where no system font has its glyphs.
std::vector<Language> languages();

// The player's choice: "auto" (the system's language when the launcher has it, else English) or a language code. It is
// the one setting the launcher and the games' F1 menu share (Interface > Menu language): a file, <home>/language, that
// both read and write. init() takes the library home, makes CB_LANGUAGE_FILE point at that file for the games the
// launcher starts and reads it (CB_LAUNCHER_LANG, when set, wins for the run and is never saved); select() takes a new
// choice and writes the file; poll() takes one a game wrote there.
void init(const std::string &home, const std::string &legacy_choice);
void select(const std::string &choice);
void poll();   // cheap; checks the file about once a second
const std::string &choice();
const std::string &active();   // the language code in use: "en" when the choice has no translation here
int generation();              // changes with every select(): the fonts are made again

// The system's language as "pt-BR" (the region when the system tells it), "" when it does not.
std::string system_language();

// The text in the language in use; the argument itself when there is no translation.
const char *tr(const char *english);
std::string tr(const std::string &english);
// tr() with each "{}" of the text replaced by the next argument (word order differs between languages).
std::string trf(const char *english, std::initializer_list<std::string> args);
// The tab's name: "Língua (Language)", its first word in the system's language, whatever the launcher is in.
std::string tab_label();

// How many of the games have the language (the game language "Automatic" follows this one): 0 for Russian, fewer than all for the ones only Returns HD has.
enum class GameSupport { None, Some, All };
GameSupport game_support(const std::string &choice);

}   // namespace i18n
