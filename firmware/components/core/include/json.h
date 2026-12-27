// Tashqaridan kelgan JSON ni xavfsiz oʻqish.
#pragma once
#include <cJSON.h>

#include <cstddef>

namespace poko {

// cJSON ichma-ich qavslarni rekursiya bilan oʻqiydi: minglab "[" yuborilsa, stek toshib qurilma qulaydi.
// Shuning uchun chuqurligi oldindan tekshiriladi. Buzuq yoki juda chuqur boʻlsa nullptr.
inline cJSON *parseJson(const char *s, size_t n) {
    int depth = 0, items = 0;
    bool text = false;
    for (size_t i = 0; i < n; ++i) {
        const char c = s[i];
        if (text) {
            if (c == '\\') ++i;
            else if (c == '"') text = false;
        } else if (c == '"') text = true;
        else if (c == '[' || c == '{') { if (++depth > 8) return nullptr; }
        else if (c == ']' || c == '}') --depth;
        else if (c == ',' && ++items > 2000) return nullptr;  // har bir element xotirada 60 baytcha joy oladi
    }
    return cJSON_ParseWithLength(s, n);
}

}  // namespace poko
