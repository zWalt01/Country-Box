// Country-Box launcher: right-to-left text (Hebrew, Arabic, Persian, ...). Dear ImGui draws characters left to right in
// the order given, so text is converted to the order and letter forms to show. For drawing only: never for a path that
// is opened or saved. Lines are laid out left to right overall (the interface is English); each part of a path between
// separators is ordered on its own, so folders stay in path order. Explicit direction controls are not handled.
#pragma once
#include <string>

bool rtl_needed(const std::string &s);             // false: the two below would return s unchanged
std::string rtl_shape(const std::string &s);       // Arabic letters in their joined forms, order unchanged
std::string rtl_reorder(const std::string &line);  // one line (no '\n'), logical to visual order
