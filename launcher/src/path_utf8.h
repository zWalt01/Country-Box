// Country-Box launcher: paths as UTF-8 text. On Windows std::filesystem::path::string() converts to the code page and
// throws "in __wide_to_char: Illegal byte sequence" for a name the code page can't hold, so it is never used on paths.
// launcher.manifest makes UTF-8 the process code page, so these strings work with the narrow file and process calls.
#pragma once
#include <filesystem>
#include <string>

// p as UTF-8 (on Windows before 10 1903: in the ANSI code page, as those calls expect there; elsewhere than Windows: p.string(), the bytes as they are). Never throws on a file name.
std::string path_utf8(const std::filesystem::path &p);

// A path read from a file of ours: launchers up to 1.0.12 wrote them in the Windows ANSI code page. UTF-8 (and, off
// Windows, anything) comes back unchanged.
std::string saved_path_utf8(const std::string &s);
