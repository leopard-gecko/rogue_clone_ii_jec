/*
 * message.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#ifndef _XOPEN_SOURCE_EXTENDED
#define _XOPEN_SOURCE_EXTENDED 1
#endif
#include <stdio.h>
#include <wchar.h>
#include <limits.h>
#include "rogue.h"
#ifdef _WIN32
#define fopen rc2_win_fopen
#endif

#ifndef SCREENFILE
#define SCREENFILE "rogue.screen"
#endif

char *screen_file = SCREENFILE;

char msg_line[256] = "";
short msg_col = 0;
boolean msg_cleared = 1;
char hunger_str[8] = "";

extern boolean cant_int, did_int, interrupted, save_is_interactive;
extern short add_strength;
extern short cur_level;

/* Reserve the marker only on intermediate pages. */
static size_t
message_page_length(const char *text, int more_width)
{
    size_t len = strlen(text);
    size_t n = utf8_prefix(text, len, DCOLS - 1);
    return n == len ? n : utf8_prefix(text, len, more_width);
}

static int
draw_message_part(const char *text, size_t n)
{
    char page[sizeof(msg_line)];
    memcpy(page, text, n);
    page[n] = 0;
    move(0, 0);
    clrtoeol();
    return utf8_draw(0, 0, page, DCOLS - 1);
}

static void
wait_more(int column)
{
    utf8_draw(0, column, MORE, DCOLS - 1 - column);
    refresh();
    wait_for_ack();
    move(0, 0);
    clrtoeol();
}

/* A direct screen clear (e.g. the skull) may leave a pending
 * acknowledgement but no message text to reflow. */
static boolean
message_row_empty(void)
{
    int col;
    for (col = 0; col < DCOLS - 1; ++col)
        if ((mvwinch(stdscr, 0, col) & A_CHARTEXT) != ' ')
            return 0;
    return 1;
}

static void
message_more(void)
{
    int marker_col = msg_col;
    int more_width = DCOLS - 1 - utf8_display_width(MORE);

    if (marker_col > more_width) {
        if (message_row_empty()) {
            /* Preserve the existing acknowledgement position on a cleared row. */
            marker_col = more_width;
        } else {
            /* The pending final page was allowed to fill the line. Recover it
             * from the same history used by Ctrl-P, without extra saved state.
             * Reflow it only now so the marker never overwrites its tail. */
            const char *page = msg_line;
            size_t n, split;
            while ((n = message_page_length(page, more_width)) && page[n])
                page += n;
            if (n && utf8_display_width(page) == msg_col &&
                (split = utf8_prefix(page, n, more_width)) > 0 && split < n) {
                marker_col = draw_message_part(page, split);
                wait_more(marker_col);
                marker_col = draw_message_part(page + split, n - split);
            } else {
                /* Unexpected display state: never overwrite the visible tail. */
                move(0, 0);
                clrtoeol();
                marker_col = 0;
            }
        }
    }
    wait_more(marker_col);
}

void
message(char *msg, boolean intrpt)
{
    const char *part;
    size_t n;
    int more_width;
    if (!save_is_interactive) return;
    if (intrpt) {
        interrupted = 1;
        md_slurp();
    }
    cant_int = 1;
    if (!msg_cleared) message_more();
    utf8_copy(msg_line, msg, sizeof(msg_line));
    part = msg_line;
    more_width = DCOLS - 1 - utf8_display_width(MORE);
    for (;;) {
        n = message_page_length(part, more_width);
        msg_col = (short)draw_message_part(part, n);
        /* The row is already clear; position the cursor without writing
         * a trailing space that could wrap into the dungeon. */
        move(0, msg_col < DCOLS - 1 ? msg_col + 1 : msg_col);
        refresh();
        msg_cleared = 0;
        if (!n || !part[n]) break;
        /* A non-displayable scalar is not a reason to loop forever. */
        if (utf8_prefix(part + n, strlen(part + n), DCOLS - 1) == 0) break;
        message_more();
        part += n;
    }
    cant_int = 0;
    if (did_int) {
        did_int = 0;
        onintr();
    }
}

void
remessage(void)
{
    char old_msg[sizeof(msg_line)];
    if (msg_line[0]) {
        (void) strcpy(old_msg, msg_line);
        message(old_msg, 0);
    }
}

void
check_message(void)
{
    if (msg_cleared) return;
    move(0, 0);
    clrtoeol();
    refresh();
    msg_cleared = 1;
}

/* X dumps the screen only during command input, not inside text fields. */
static int
read_key(boolean text_input)
{
    int ch;
    for (;;) {
#ifdef _WIN32
        ch = rc2_win_key(text_input);
#else
        ch = md_read_key();
#endif
        if (ch == EOF) clean_up("");
        switch (ch) {
        case '\022':
            wrefresh(curscr);
            break;
#ifdef UNIX
        case '\032':
            tstp();
            break;
#endif
        case 'X':
            if (text_input) return ch;
            save_screen();
            break;
        default:
            return ch;
        }
    }
}

static void
show_input(const char *prompt, const char *buf, size_t len, boolean do_echo)
{
    int start, room, width;
    size_t offset = 0;
    uint32_t cp;
    size_t n;
    move(0, 0);
    clrtoeol();
    start = utf8_draw(0, 0, prompt, DCOLS - 12) + 1;
    room = DCOLS - 1 - start;
    width = do_echo ? utf8_display_width(buf) : 0;
    while (offset < len && width > room) {
        n = utf8_decode(buf + offset, len - offset, &cp);
        if (!n) break;
        width -= utf8_cell_width(cp);
        offset += n;
    }
    if (do_echo) width = utf8_draw(0, start, buf + offset, room);
    move(0, start + width);
    refresh();
}

int
get_input_line(char *prompt, char *insert, char *buf, size_t capacity,
    char *if_cancelled, boolean add_blank, boolean do_echo)
{
    int ch, pending = -1, expected, j;
    size_t len, limit;
    char seq[4];
    uint32_t cp;
    if (capacity < (size_t)(add_blank ? 2 : 1)) return 0;
    limit = capacity - (add_blank ? 2 : 1);
    utf8_copy(buf, insert, limit + 1);
    len = strlen(buf);
    message(prompt, 0);
    show_input(prompt, buf, len, do_echo);
    for (;;) {
        ch = pending >= 0 ? pending : read_key(1);
        pending = -1;
        if (ch == '\r' || ch == '\n' || ch == CANCEL) break;
        if (ch == '\b' || ch == 127) {
            len = utf8_previous(buf, len);
        } else if ((expected = utf8_expected_bytes((unsigned char)ch)) > 0) {
            seq[0] = (char)ch;
            for (j = 1; j < expected; ++j) {
                int next = read_key(1);
                if ((next & 0xc0) != 0x80) {
                    pending = next;
                    break;
                }
                seq[j] = (char)next;
            }
            if (j == expected && utf8_decode(seq, (size_t)expected, &cp) &&
                utf8_cell_width(cp) >= 0 && (len || (cp != ' ' && utf8_cell_width(cp) > 0)) &&
                len + (size_t)expected <= limit) {
                memcpy(buf + len, seq, (size_t)expected);
                len += (size_t)expected;
            }
        }
        buf[len] = 0;
        show_input(prompt, buf, len, do_echo);
    }
    check_message();
    if (!add_blank) while (len && buf[len-1] == ' ') --len;
    if (ch == CANCEL || !len) {
        buf[0] = 0;
        if (if_cancelled) message(if_cancelled, 0);
        return 0;
    }
    if (add_blank) buf[len++] = ' ';
    buf[len] = 0;
    return (int)len;
}

int
rgetchar(void)
{
    return read_key(0);
}

void
select_language(void)
{
    int ch;
    message("Language [j: 日本語 / e: English] (Esc: Cancel)", 0);
    for (;;) {
        ch = read_key(1);
        if (ch == CANCEL) {
            check_message();
            return;
        }
        if (ch == 'j' || ch == 'J' || ch == 'e' || ch == 'E') break;
        sound_bell();
    }
    check_message();
    rogue_set_language(ch == 'j' || ch == 'J');
    print_stats(STAT_ALL | STAT_REDRAW);
    message(JSTR("日本語表示に切り替えました。", "Language changed to English."), 0);
}
/*
Level: 99 Gold: 999999 Hp: 999(999) Str: 99(99) Arm: 99 Exp: 21/10000000 Hungry
0    5    1    5    2    5    3    5    4    5    5    5    6    5    7    5
*/

void
print_stats(int stat_mask)
{
	char buf[16];
	boolean label;
	int row = DROWS - 1;

	label = (stat_mask & STAT_LABEL) ? 1 : 0;
	if (label) {
		move(row, 0);
		clrtoeol();
	}

	if (stat_mask & STAT_LEVEL) {
		if (label) {
			utf8_draw(row, 0, JSTR("階: ", "Level: "), 7);
		}
		/* max level taken care of in make_level() */
		sprintf(buf, "%d", cur_level);
		mvaddstr(row, JSTR(4, 7), buf);
		pad(buf, 2);
	}
	if (stat_mask & STAT_GOLD) {
		if (label) {
			if (!(stat_mask & STAT_REDRAW) && (rogue.gold > MAX_GOLD)) {
				rogue.gold = MAX_GOLD;
			}
			utf8_draw(row, JSTR(7, 10), JSTR("金塊: ", "Gold: "), 6);
		}
		sprintf(buf, "%ld", rogue.gold);
		mvaddstr(row, JSTR(13, 16), buf);
		pad(buf, 6);
	}
	if (stat_mask & STAT_HP) {
		if (label) {
			utf8_draw(row, JSTR(19, 23), JSTR("体力: ", "Hp: "), 6);
			if (!(stat_mask & STAT_REDRAW) && (rogue.hp_max > MAX_HP)) {
				rogue.hp_current -= (rogue.hp_max - MAX_HP);
				rogue.hp_max = MAX_HP;
			}
		}
		sprintf(buf, "%d(%d)", rogue.hp_current, rogue.hp_max);
		mvaddstr(row, JSTR(25, 27), buf);
		pad(buf, 8);
	}
	if (stat_mask & STAT_STRENGTH) {
		if (label) {
			utf8_draw(row, JSTR(33, 36), JSTR("強さ: ", "Str: "), 6);
		}
		if (!(stat_mask & STAT_REDRAW) && (rogue.str_max > MAX_STRENGTH)) {
			rogue.str_current -= (rogue.str_max - MAX_STRENGTH);
			rogue.str_max = MAX_STRENGTH;
		}
		sprintf(buf, "%d(%d)", (rogue.str_current + add_strength),
			rogue.str_max);
		mvaddstr(row, JSTR(39, 41), buf);
		pad(buf, 6);
	}
	if (stat_mask & STAT_ARMOR) {
		if (label) {
			utf8_draw(row, JSTR(46, 48), JSTR("守備: ", "Arm: "), 6);
		}
		if (!(stat_mask & STAT_REDRAW) && (rogue.armor && (rogue.armor->d_enchant > MAX_ARMOR))) {
			rogue.armor->d_enchant = MAX_ARMOR;
		}
		sprintf(buf, "%d", get_armor_class(rogue.armor));
		mvaddstr(row, JSTR(52, 53), buf);
		pad(buf, 2);
	}
	if (stat_mask & STAT_EXP) {
		if (label) {
			utf8_draw(row, JSTR(55, 56), JSTR("経験: ", "Exp: "), 6);
		}
		/*  Max exp taken care of in add_exp() */
		sprintf(buf, "%d/%ld", rogue.exp, rogue.exp_points);
		mvaddstr(row, 61, buf);
		pad(buf, 11);
	}
	if (stat_mask & STAT_HUNGER) {
		move(row, 73);
		clrtoeol();
		utf8_draw(row, 73, rogue_hunger_text(hunger_str), DCOLS - 1 - 73);
		clrtoeol();
	}
	refresh();
}

void
pad(char *s, short n)
{
	short i;

	for (i = utf8_display_width(s); i < n; i++) {
		addch(' ');
	}
}

void
save_screen(void)
{
    FILE *fp;
    char screen_name_buffer[256];
    char *screen_name = expand_file_name(screen_file, screen_name_buffer);
    int i, j, row, col;
    getyx(stdscr, row, col);
    if (!screen_name || (fp = fopen(screen_name, "w")) == NULL) {
        sound_bell();
        return;
    }
    for (i = 0; i < DROWS; ++i) {
        char buf[DCOLS * 24 + 1];
        size_t used = 0;
        for (j = 0; j < DCOLS;) {
#if defined(_WIN32)
            {
                uint32_t cp = (uint32_t)(mvwinch(stdscr, i, j) & A_CHARTEXT);
                int w = utf8_cell_width(cp);
                if (w <= 0) { buf[used++] = ' '; ++j; continue; }
                if (cp < 0x80) buf[used++] = (char)cp;
                else if (cp < 0x800) { buf[used++] = (char)(0xc0 | (cp >> 6)); buf[used++] = (char)(0x80 | (cp & 63)); }
                else if (cp < 0x10000) { buf[used++] = (char)(0xe0 | (cp >> 12)); buf[used++] = (char)(0x80 | ((cp >> 6) & 63)); buf[used++] = (char)(0x80 | (cp & 63)); }
                else { buf[used++] = (char)(0xf0 | (cp >> 18)); buf[used++] = (char)(0x80 | ((cp >> 12) & 63)); buf[used++] = (char)(0x80 | ((cp >> 6) & 63)); buf[used++] = (char)(0x80 | (cp & 63)); }
                j += w;
                continue;
            }
#elif defined(NCURSES_WIDECHAR) && NCURSES_WIDECHAR && defined(CCHARW_MAX)
            cchar_t cell;
            wchar_t chars[CCHARW_MAX + 1];
            attr_t attr;
            short pair;
            if (mvwin_wch(stdscr, i, j, &cell) != ERR &&
                getcchar(&cell, chars, &attr, &pair, NULL) != ERR && chars[0]) {
                int w = utf8_cell_width((uint32_t)chars[0]);
                size_t k;
                mbstate_t state = {0};
                for (k = 0; k < CCHARW_MAX && chars[k]; ++k) {
                    char mb[MB_LEN_MAX];
                    size_t n = wcrtomb(mb, chars[k], &state);
                    if (n == (size_t)-1 || n > sizeof(buf) - 1 - used) break;
                    memcpy(buf + used, mb, n);
                    used += n;
                }
                j += w > 0 ? w : 1;
                continue;
            }
#endif
            {
                int c = rogue_mvinch(i, j++);
                buf[used++] = (c >= 32 && c < 127) ? (char)c : ' ';
            }
        }
        while (used && buf[used-1] == ' ') --used;
        buf[used] = 0;
        fputs(buf, fp);
        putc('\n', fp);
    }
    fclose(fp);
    move(row, col);
}

void
sound_bell(void)
{
	putchar(7);
	fflush(stdout);
}

boolean
is_digit(short ch)
{
	return((ch >= '0') && (ch <= '9'));
}

int
r_index(char *str, int ch, boolean last)
{
	int i = 0;

	if (last) {
		for (i = strlen(str) - 1; i >= 0; i--) {
			if (str[i] == ch) {
				return(i);
			}
		}
	} else {
		for (i = 0; str[i]; i++) {
			if (str[i] == ch) {
				return(i);
			}
		}
	}
	return(-1);
}
