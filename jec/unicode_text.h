/* UTF-8 text helpers for the system-curses port of Rogue Clone II. */
#ifndef RC2_UNICODE_TEXT_H
#define RC2_UNICODE_TEXT_H
#include <stddef.h>
#include <stdint.h>
int utf8_expected_bytes(unsigned char first);
size_t utf8_decode(const char *s, size_t available, uint32_t *cp);
int utf8_cell_width(uint32_t cp);
int utf8_display_width(const char *s);
size_t utf8_prefix(const char *s, size_t bytes, int cells);
int utf8_safe_len(const char *s, int maxlen);
void utf8_copy(char *dst, const char *src, size_t capacity);
size_t utf8_previous(const char *s, size_t len);
/* Draw at most cells columns, never wrap to another row. */
int utf8_draw(int row, int col, const char *s, int cells);
#endif
