/* UTF-8 text helpers for the system-curses port of Rogue Clone II. */
#define _XOPEN_SOURCE 700
#include <wchar.h>
#include <limits.h>
#include "rogue.h"
#include "unicode_text.h"

int utf8_expected_bytes(unsigned char c)
{
    if (c < 0x80) return 1;
    if (c >= 0xc2 && c <= 0xdf) return 2;
    if (c >= 0xe0 && c <= 0xef) return 3;
    if (c >= 0xf0 && c <= 0xf4) return 4;
    return 0;
}

size_t utf8_decode(const char *s, size_t available, uint32_t *cp)
{
    unsigned char first;
    uint32_t v;
    int i, n;
    if (!available || !*s) return 0;
    first = (unsigned char)s[0];
    n = utf8_expected_bytes(first);
    if (!n || (size_t)n > available) return 0;
    v = first & (n == 1 ? 0x7f : n == 2 ? 0x1f : n == 3 ? 0x0f : 0x07);
    for (i = 1; i < n; ++i) {
        unsigned char b = (unsigned char)s[i];
        if ((b & 0xc0) != 0x80) return 0;
        v = (v << 6) | (b & 0x3f);
    }
    if ((n == 2 && v < 0x80) || (n == 3 && v < 0x800) ||
        (n == 4 && v < 0x10000) || (v >= 0xd800 && v <= 0xdfff) ||
        v > 0x10ffff) return 0;
    *cp = v;
    return (size_t)n;
}

int utf8_cell_width(uint32_t cp)
{
#ifdef _WIN32
    return rc2_win_width(cp);
#else
    if (cp < 0x20 || (cp >= 0x7f && cp < 0xa0) || cp > (uint32_t)WCHAR_MAX)
        return -1;
    return wcwidth((wchar_t)cp);
#endif
}

size_t utf8_prefix(const char *s, size_t bytes, int cells)
{
    size_t pos = 0, len = strlen(s), n;
    int used = 0, w;
    uint32_t cp;
    if (bytes > len) bytes = len;
    while (pos < bytes) {
        n = utf8_decode(s + pos, bytes - pos, &cp);
        if (!n) break;
        w = utf8_cell_width(cp);
        if (w < 0 || (cells >= 0 && w > cells - used)) break;
        used += w;
        pos += n;
    }
    return pos;
}

int utf8_display_width(const char *s)
{
    size_t pos = 0, len = strlen(s), n;
    int used = 0, w;
    uint32_t cp;
    while (pos < len) {
        n = utf8_decode(s + pos, len - pos, &cp);
        if (!n) break;
        w = utf8_cell_width(cp);
        if (w < 0) break;
        used += w;
        pos += n;
    }
    return used;
}

int utf8_safe_len(const char *s, int maxlen)
{
    /* Byte-boundary validation does not depend on the current locale. */
    size_t len = strlen(s), pos = 0, n;
    uint32_t cp;
    if (maxlen < 0) return 0;
    if (len > (size_t)maxlen) len = (size_t)maxlen;
    while (pos < len && (n = utf8_decode(s + pos, len - pos, &cp)) != 0)
        pos += n;
    return (int)pos;
}

void utf8_copy(char *dst, const char *src, size_t capacity)
{
    size_t n;
    if (!capacity) return;
    n = (size_t)utf8_safe_len(src, (int)(capacity - 1));
    memmove(dst, src, n);
    dst[n] = 0;
}

size_t utf8_previous(const char *s, size_t len)
{
    if (!len) return 0;
    --len;
    while (len && ((unsigned char)s[len] & 0xc0) == 0x80) --len;
    return len;
}

int utf8_draw(int row, int col, const char *s, int cells)
{
    size_t n;
    int width = 0;
    char tmp[DCOLS * 16 + 1];
    if (row < 0 || row >= DROWS || col < 0 || col >= DCOLS || cells <= 0)
        return 0;
    /* Reserve the rightmost cell so curses never advances to the next row. */
    if (cells > DCOLS - 1 - col) cells = DCOLS - 1 - col;
    n = utf8_prefix(s, sizeof(tmp) - 1, cells);
    memcpy(tmp, s, n);
    tmp[n] = 0;
    width = utf8_display_width(tmp);
    if (move(row, col) != ERR && n) {
#ifdef _WIN32
        rc2_win_draw(tmp);
#else
        addnstr(tmp, (int)n);
#endif
    }
    return width;
}
