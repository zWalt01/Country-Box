#include "path_utf8.h"

#ifdef _WIN32
#include <windows.h>

static std::string narrow(const std::wstring &w) {
    if (w.empty()) return "";
    // The process code page: UTF-8 from launcher.manifest, but still the system's ANSI one on Windows before 10 1903,
    // where the narrow file calls expect that. No flags and no "used default char" (CP_UTF8 takes neither): a character
    // the code page lacks becomes '?' instead of an error.
    UINT cp = GetACP();
    int n = WideCharToMultiByte(cp, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(cp, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

std::string path_utf8(const std::filesystem::path &p) { return narrow(p.native()); }

std::string saved_path_utf8(const std::string &s) {
    if (s.empty() || GetACP() != CP_UTF8 || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), (int)s.size(), nullptr, 0)) return s;
    // GetACP() is UTF-8 in this process (the manifest): ask for the system's own ANSI code page
    UINT acp = 1252;
    GetLocaleInfoEx(LOCALE_NAME_SYSTEM_DEFAULT, LOCALE_IDEFAULTANSICODEPAGE | LOCALE_RETURN_NUMBER, (LPWSTR)&acp,
                    sizeof acp / sizeof(WCHAR));
    int n = MultiByteToWideChar(acp, 0, s.data(), (int)s.size(), nullptr, 0);
    if (n <= 0) return "";
    std::wstring w(n, L'\0');
    MultiByteToWideChar(acp, 0, s.data(), (int)s.size(), w.data(), n);
    return narrow(w);
}
#else
std::string path_utf8(const std::filesystem::path &p) { return p.string(); }
std::string saved_path_utf8(const std::string &s) { return s; }
#endif
