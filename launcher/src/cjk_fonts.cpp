// Country-Box launcher: the built-in Chinese, Japanese and Korean fonts (see glyphs.h). Noto Sans CJK cut down to the
// launcher's own text by make_cjk_fonts.py; core/runtime/ui/fonts/OFL-NotoSansCJK.txt is its licence.
#include "glyphs.h"

static const unsigned char kJa[] = {
#embed "../../core/runtime/ui/fonts/NotoSansCJK-ja.subset.otf"
};
static const unsigned char kKo[] = {
#embed "../../core/runtime/ui/fonts/NotoSansCJK-ko.subset.otf"
};
static const unsigned char kZhHans[] = {
#embed "../../core/runtime/ui/fonts/NotoSansCJK-zh-Hans.subset.otf"
};
static const unsigned char kZhHant[] = {
#embed "../../core/runtime/ui/fonts/NotoSansCJK-zh-Hant.subset.otf"
};

const EmbeddedFont kEmbeddedCjk[] = {
    {"ja", kJa, sizeof kJa},
    {"ko", kKo, sizeof kKo},
    {"zh-Hans", kZhHans, sizeof kZhHans},
    {"zh-Hant", kZhHant, sizeof kZhHant},
};
const int kEmbeddedCjkCount = 4;
