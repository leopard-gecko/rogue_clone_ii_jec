/* Win32-specific interface; no Windows SDK types in shared game sources. */
#ifndef RC2_WINDOWS_H
#define RC2_WINDOWS_H
#include <stdio.h>
#include <stdint.h>
void rc2_win_start(int *argc, char ***argv);
void rc2_win_write(FILE *fp, const char *s);
int rc2_win_japanese(void);
FILE *rc2_win_fopen(const char *path, const char *mode);
int rc2_win_key(int text_input);
int rc2_win_width(uint32_t cp);
int rc2_win_draw(const char *s);
int rc2_win_resize_retry(void);
void rc2_win_cursor_restore(void);
void rc2_win_poll(void);
void rc2_win_idle(int enabled);
void rc2_win_score_wait(void);
#endif
