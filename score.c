/*
 * score.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#include <stdio.h>
#include <errno.h>
#include "rogue.h"
#ifdef _WIN32
#define fopen rc2_win_fopen
#endif

#ifndef SCOREFILE
#define SCOREFILE "rogue.scores"
#endif

char *score_file = SCOREFILE;

extern char login_name[];
extern char *m_names[];
extern short max_level;
extern boolean score_only, show_skull, msg_cleared;
extern char msg_line[256];
extern short msg_col;
extern char *byebye_string, *nick_name;

void
killed_by(object *monster, short other)
{
	char buf[256];

	md_ignore_signals();

	if (other != QUIT) {
		rogue.gold = ((rogue.gold * 9) / 10);
	}

	if (other) {
		switch(other) {
		case HYPOTHERMIA:
			(void) strcpy(buf, JSTR("寒さにより死す", "died of hypothermia"));
			break;
		case STARVATION:
			(void) strcpy(buf, JSTR("飢えにより死す", "died of starvation"));
			break;
		case POISON_DART:
			(void) strcpy(buf, JSTR("毒矢により死す", "killed by a dart"));
			break;
		case QUIT:
			(void) strcpy(buf, JSTR("逃亡す", "quit"));
			break;
		}
	} else if (rogue_lang_is_japanese) {
        snprintf(buf, sizeof buf, "%sと戦いて死す", rogue_local_name(m_names[monster->m_char - 'A']));
    } else {
		(void) strcpy(buf, "Killed by ");
		if (is_vowel(m_names[monster->m_char - 'A'][0])) {
			(void) strcat(buf, "an ");
		} else {
			(void) strcat(buf, "a ");
		}
		(void) strcat(buf, m_names[monster->m_char - 'A']);
	}
	(void) strcat(buf, JSTR("。 所持金は", " with "));
	sprintf(buf+strlen(buf), JSTR("＄%ld", "%ld gold"), rogue.gold);
	if ((!other) && show_skull) {
		clear();
		mvaddstr(4, 32, "__---------__");
		mvaddstr(5, 30, "_~             ~_");
		mvaddstr(6, 29, "/                 \\");
		mvaddstr(7, 28, "~                   ~");
		mvaddstr(8, 27, "/                     \\");
		mvaddstr(9, 27, "|    XXXX     XXXX    |");
		mvaddstr(10, 27, "|    XXXX     XXXX    |");
		mvaddstr(11, 27, "|    XXX       XXX    |");
		mvaddstr(12, 28, "\\         @         /");
		mvaddstr(13, 29, "--\\     @@@     /--");
		mvaddstr(14, 30, "| |    @@@    | |");
		mvaddstr(15, 30, "| |           | |");
		mvaddstr(16, 30, "| vvVvvvvvvvVvv |");
		mvaddstr(17, 30, "|  ^^^^^^^^^^^  |");
		mvaddstr(18, 31, "\\_           _/");
		mvaddstr(19, 33, "~---------~");
		center(21, (nick_name[0] ? nick_name : login_name));
		center(22, buf);
		/* Continuous combat can leave no pending message.  Ensure the
		 * skull still gets the original top-row acknowledgement, without
		 * changing its position when a message was already pending. */
		if (msg_cleared) {
			msg_col = 0;
			msg_cleared = 0;
		}
	} else {
		message(buf, 0);
	}
	message("", 0);
	put_scores(monster, other);
}

void
win(void)
{
	short message_col = JSTR(2, 11);

	unwield(rogue.weapon);		/* disarm and relax */
	unwear(rogue.armor);
	un_put_on(rogue.left_ring);
	un_put_on(rogue.right_ring);

	clear();
	mvaddstr(10, 11, "@   @  @@@   @   @      @  @  @   @@@   @   @   @");
	mvaddstr(11, 11, " @ @  @   @  @   @      @  @  @  @   @  @@  @   @");
	mvaddstr(12, 11, "  @   @   @  @   @      @  @  @  @   @  @ @ @   @");
	mvaddstr(13, 11, "  @   @   @  @   @      @  @  @  @   @  @  @@");
	mvaddstr(14, 11, "  @    @@@    @@@        @@ @@    @@@   @   @   @");
	utf8_draw(17, message_col, JSTR("おめでとう！君は戦士ギルドの一員として認められた。", "Congratulations,  you have  been admitted  to  the"), DCOLS - 1 - message_col);
	utf8_draw(18, message_col, JSTR("故郷へ帰り、すべての宝物を素晴らしい値段で売却し、", "Fighters' Guild.   You return home,  sell all your"), DCOLS - 1 - message_col);
	utf8_draw(19, message_col, JSTR("悠々自適な暮らしを手に入れたということである・・・", "treasures at great profit and retire into comfort."), DCOLS - 1 - message_col);
	message("", 0);
	message("", 0);
	id_all();
	sell_pack();
	put_scores((object *) 0, WIN);
}

void
quit(boolean from_intrpt)
{
    WINDOW *saved = NULL;
    short orow = rogue.row, ocol = rogue.col;
    boolean mc = msg_cleared;
    short old_col = msg_col;
    char old_msg[sizeof(msg_line)];

    md_ignore_signals();
    if (from_intrpt) {
        saved = dupwin(stdscr);
        memcpy(old_msg, msg_line, sizeof(old_msg));
    }
    check_message();
    message(JSTR("本当にやめますか？", "really quit?"), 1);
    if (rgetchar() != 'y') {
        md_heed_signals();
        check_message();
        if (saved) {
            copywin(saved, stdscr, 0, 0, 0, 0, 0, DCOLS - 1, 0);
            delwin(saved);
            memcpy(msg_line, old_msg, sizeof(old_msg));
            msg_col = old_col;
            msg_cleared = mc;
            move(orow, ocol);
            refresh();
        }
        return;
    }
    if (saved) delwin(saved);
    if (from_intrpt) clean_up(byebye_string);
    check_message();
    killed_by((object *) 0, QUIT);
}

static void
trim_trailing_spaces(char *s)
{
	short len;

	len = strlen(s);
	while ((len > 0) && (s[len - 1] == ' ')) {
		s[--len] = 0;
	}
}

static void
pad_display_width(char *s, short cols, short size)
{
	short len, width;

	len = strlen(s);
	width = utf8_display_width(s);
	while ((width < cols) && (len < (size - 1))) {
		s[len++] = ' ';
		width++;
	}
	s[len] = 0;
}

void
put_scores(object *monster, short other)
{
	short i, n, rank = 10, x, ne = 0, found_player = -1;
	char scores[10][82];
	char n_names[10][30];
	char buf[160];
	char score_name_buffer[256];
	char *score_name;
	FILE *fp;
	long s;

	for (i = 0; i < 10; i++) {
		(void) memset(scores[i], 0, sizeof(scores[i]));
		(void) memset(n_names[i], 0, sizeof(n_names[i]));
	}

	score_name = expand_file_name(score_file, score_name_buffer);
	if (!score_name) clean_up(JSTR("得点ファイルのパスが不正です。", "invalid score file path"));

	/* Only create a new file if it is absent; never truncate on an
	 * unrelated access failure. Binary mode also works on Windows. */
	fp = fopen(score_name, score_only ? "rb" : "r+b");
	if (!fp && errno == ENOENT) {
		fp = fopen(score_name, "a+b");
		if (fp && !score_only) {
			fclose(fp);
			fp = fopen(score_name, "r+b");
		}
	}
	if (!fp) {
		message(JSTR("得点ファイルがオープンできません。", "cannot read/write/create score file"), 0);
		sf_error();
	}
	rewind(fp);
	(void) xxx(1);

	for (i = 0; i < 10; i++) {
		if (((n = fread(scores[i], sizeof(char), 80, fp)) < 80) && (n != 0)) {
			sf_error();
		} else if (n != 0) {
			xxxx(scores[i], 80);
			scores[i][80] = 0;
			if ((n = fread(n_names[i], sizeof(char), 30, fp)) < 30) {
				sf_error();
			}
			xxxx(n_names[i], 30);
			n_names[i][29] = 0;
			utf8_copy(n_names[i], n_names[i], 30);
		} else {
			if (ferror(fp)) sf_error();
			break;
		}
		ne++;
		if (!score_only) {
			if (!name_cmp(scores[i]+15, login_name)) {
				x = 5;
				while (x < 79 && scores[i][x] == ' ') {
					x++;
				}
				s = lget_number(scores[i] + x);
				if (rogue.gold < s) {
					score_only = 1;
				} else {
					found_player = i;
				}
			}
		}
	}
	if (found_player != -1) {
		ne--;
		for (i = found_player; i < ne; i++) {
			(void) strcpy(scores[i], scores[i+1]);
			(void) strcpy(n_names[i], n_names[i+1]);
		}
	}
	if (!score_only) {
		for (i = 0; i < ne; i++) {
			x = 5;
			while (x < 79 && scores[i][x] == ' ') {
				x++;
			}
			s = lget_number(scores[i] + x);

			if (rogue.gold >= s) {
				rank = i;
				break;
			}
		}
		if (ne == 0) {
			rank = 0;
		} else if ((ne < 10) && (rank == 10)) {
			rank = ne;
		}
		if (rank < 10) {
			insert_score(scores, n_names, nick_name, rank, ne, monster,
				other);
			if (ne < 10) {
				ne++;
			}
		}
		rewind(fp);
	}

	clear();
	utf8_draw(3, 30, JSTR("最 高 得 点 者", "Top  Ten  Rogueists"), DCOLS-31);
	utf8_draw(8, 0, JSTR("順位    得点   名前", "Rank   Score   Name"), DCOLS-1);

	md_ignore_signals();

	(void) xxx(1);

	for (i = 0; i < ne; i++) {
		if (i == rank) {
			standout();
		}
		if (i == 9) {
			scores[i][0] = '1';
			scores[i][1] = '0';
		} else {
			scores[i][0] = ' ';
			scores[i][1] = i + '1';
		}
		nickize(buf, scores[i], n_names[i]);
		trim_trailing_spaces(buf);
		buf[utf8_prefix(buf, strlen(buf), DCOLS - 1)] = 0;
		if (i == rank) {
			pad_display_width(buf, DCOLS - 1, sizeof(buf));
		}
		utf8_draw(i+10, 0, buf, DCOLS - 1);
		if (rank < 10) {
			char name_out[30];

			xxxx(scores[i], 80);
			if (fwrite(scores[i], 1, 80, fp) != 80) sf_error();
			(void) memset(name_out, 0, sizeof(name_out));
			utf8_copy(name_out, n_names[i], sizeof(name_out));
			xxxx(name_out, 30);
			if (fwrite(name_out, 1, 30, fp) != 30) sf_error();
		}
		if (i == rank) {
			standend();
		}
	}
	refresh();
	if (fclose(fp) != 0) sf_error();
#ifdef _WIN32
    rc2_win_score_wait();
#else
	message("", 0);
#endif
	clean_up("");
}

void
insert_score(char scores[][82], char n_names[][30], char *n_name, short rank, short n, object *monster, int other)
{
	short i;
	char buf[256];

	if (n > 0) {
		for (i = n; i > rank; i--) {
			if ((i < 10) && (i > 0)) {
				(void) strcpy(scores[i], scores[i-1]);
				(void) strcpy(n_names[i], n_names[i-1]);
			}
		}
	}
	/* Language-neutral score reason. The 80 + 30 byte record and
	 * original ranking/login fields are unchanged. */
	snprintf(buf, sizeof(buf), "%2d    %6ld   %s: @RC2:%d:%d:%c:%d",
		rank+1, rogue.gold, login_name, other, max_level,
		other ? '-' : monster->m_char, (other != WIN) && has_amulet());
	i = utf8_safe_len(buf, 79);
	for (; i < 79; i++) {
		buf[i] = ' ';
	}
	buf[79] = 0;
	(void) strcpy(scores[rank], buf);
	(void) memset(n_names[rank], 0, 30);
	utf8_copy(n_names[rank], n_name, 30);
}

int
is_vowel(short ch)
{
	return( (ch == 'a') ||
		(ch == 'e') ||
		(ch == 'i') ||
		(ch == 'o') ||
		(ch == 'u') );
}

void
sell_pack(void)
{
	object *obj;
	short row = 2, val;
	char buf[256];

	obj = rogue.pack.next_object;

	clear();
	utf8_draw(1, 0, JSTR(" 価格      持ちもの", "Value      Item"), DCOLS-1);

	while (obj) {
		if (obj->what_is != FOOD) {
			obj->identified = 1;
			val = get_value(obj);
			rogue.gold += val;

			if (row < DROWS) {
				char desc[256];
				get_desc(obj, desc);
				snprintf(buf, sizeof(buf), "%5d      ", val);
				utf8_copy(buf+strlen(buf), desc, sizeof(buf)-strlen(buf));
				utf8_draw(row++, 0, buf, DCOLS - 1);
			}
		}
		obj = obj->next_object;
	}
	refresh();
	if (rogue.gold > MAX_GOLD) {
		rogue.gold = MAX_GOLD;
	}
	message("", 0);
}

int
get_value(object *obj)
{
	short wc;
	int val = 0;

	wc = obj->which_kind;

	switch(obj->what_is) {
	case WEAPON:
		val = id_weapons[wc].value;
		if ((wc == ARROW) || (wc == DAGGER) || (wc == SHURIKEN) ||
			(wc == DART)) {
			val *= obj->quantity;
		}
		val += (obj->d_enchant * 85);
		val += (obj->hit_enchant * 85);
		break;
	case ARMOR:
		val = id_armors[wc].value;
		val += (obj->d_enchant * 75);
		if (obj->is_protected) {
			val += 200;
		}
		break;
	case WAND:
		val = id_wands[wc].value * (obj->class + 1);
		break;
	case SCROL:
		val = id_scrolls[wc].value * obj->quantity;
		break;
	case POTION:
		val = id_potions[wc].value * obj->quantity;
		break;
	case AMULET:
		val = 5000;
		break;
	case RING:
		val = id_rings[wc].value * (obj->class + 1);
		break;
	}
	if (val <= 0) {
		val = 10;
	}
	return(val);
}

void
id_all(void)
{
	short i;

	for (i = 0; i < SCROLS; i++) {
		id_scrolls[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < WEAPONS; i++) {
		id_weapons[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < ARMORS; i++) {
		id_armors[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < WANDS; i++) {
		id_wands[i].id_status = IDENTIFIED;
	}
	for (i = 0; i < POTIONS; i++) {
		id_potions[i].id_status = IDENTIFIED;
	}
}

int
name_cmp(char *s1, char *s2)
{
	short i = 0;
	int r;

	while (s1[i] && s1[i] != ':') {
		i++;
	}
	if (!s1[i]) return strcmp(s1, s2);
	s1[i] = 0;
	r = strcmp(s1, s2);
	s1[i] = ':';
	return(r);
}

void
xxxx(char *buf, short n)
{
	short i;
	unsigned char c;

	for (i = 0; i < n; i++) {

		/* It does not matter if accuracy is lost during this assignment */
		c = (unsigned char) xxx(0);

		buf[i] ^= c;
	}
}

long
xxx(boolean st)
{
	static long f, s;
	long r;

	if (st) {
		f = 37;
		s = 7;
		return(0L);
	}
	r = ((f * s) + 9337) % 8887;
	f = s;
	s = r;
	return(r);
}

/* Decode a new compact record or an old, complete English reason.
 * Unrecognized/truncated legacy text is displayed verbatim, never guessed. */
static int
parse_score_reason(const char *reason, int *other, int *level, char *mchar, int *amulet)
{
    static const char *const old_reasons[] = {
        NULL, "died of hypothermia", "died of starvation", "killed by a dart",
        "quit", "a total winner"
    };
    int n = 0, i;
    const char *suffix, *name;
    char *end;
    long v;
    if (!strncmp(reason, "@RC2:", 5)) {
        if (sscanf(reason, "@RC2:%1d:%5d:%c:%1d%n", other, level, mchar, amulet, &n) != 4)
            return 0;
        suffix = reason + n;
    } else {
        *other = 0;
        *mchar = '-';
        *amulet = 0;
        suffix = NULL;
        for (i = HYPOTHERMIA; i <= WIN; i++) {
            size_t len = strlen(old_reasons[i]);
            if (!strncmp(reason, old_reasons[i], len) && !strncmp(reason + len, " on level ", 10)) {
                *other = i;
                suffix = reason + len;
                break;
            }
        }
        if (!suffix && !strncmp(reason, "killed by ", 10)) {
            name = reason + 10;
            if (!strncmp(name, "an ", 3)) name += 3;
            else if (!strncmp(name, "a ", 2)) name += 2;
            for (i = 0; i < 26; i++) {
                size_t len = strlen(m_names[i]);
                if (!strncmp(name, m_names[i], len) && !strncmp(name + len, " on level ", 10)) {
                    *mchar = 'A' + i;
                    suffix = name + len;
                    break;
                }
            }
        }
        if (!suffix) return 0;
        errno = 0;
        v = strtol(suffix + 10, &end, 10);
        if (errno || end == suffix + 10 || v < 0 || v > 32767) return 0;
        *level = (int)v;
        suffix = end;
        if (!strncmp(suffix, " with amulet", 12)) {
            *amulet = 1;
            suffix += 12;
        }
    }
    while (*suffix == ' ') suffix++;
    return !*suffix && *other >= 0 && *other <= WIN && *level >= 0 && *level <= 32767 &&
        (*other ? *mchar == '-' : (*mchar >= 'A' && *mchar <= 'Z')) &&
        (*amulet == 0 || *amulet == 1) && (*other != WIN || !*amulet);
}

static void
format_score_reason(char *buf, size_t size, int other, int level, char mchar, int amulet)
{
    const char *reason = "";
    char monster_reason[100];
    switch (other) {
    case HYPOTHERMIA: reason = JSTR("寒さにより死す", "died of hypothermia"); break;
    case STARVATION: reason = JSTR("飢えにより死す", "died of starvation"); break;
    case POISON_DART: reason = JSTR("毒矢により死す", "killed by a dart"); break;
    case QUIT: reason = JSTR("逃亡す", "quit"); break;
    case WIN: reason = JSTR("勝利者", "a total winner"); break;
    default:
        if (rogue_lang_is_japanese)
            snprintf(monster_reason, sizeof(monster_reason), "%sと戦いて死す", rogue_local_name(m_names[mchar - 'A']));
        else
            snprintf(monster_reason, sizeof(monster_reason), "killed by %s %s",
                is_vowel(m_names[mchar - 'A'][0]) ? "an" : "a", m_names[mchar - 'A']);
        reason = monster_reason;
        break;
    }
    if (rogue_lang_is_japanese)
        snprintf(buf, size, "地下%d階にて%s%s", level, reason, amulet ? " 魔除けを手に" : "");
    else
        snprintf(buf, size, "%s on level %d %s", reason, level, amulet ? "with amulet" : "");
}

void
nickize(char *buf, char *score, char *n_name)
{
    const char *name = score + 15;
    const char *colon = strchr(name, ':');
    const char *reason;
    char translated[160], mchar;
    int other, level, amulet;
    int name_len;
    if (!colon) {
        snprintf(buf, 160, "%s", score);
        return;
    }
    name_len = (int)(colon - name);
    if (n_name[0]) {
        name = n_name;
        name_len = (int)strlen(n_name);
    }
    reason = colon + 1;
    while (*reason == ' ') reason++;
    if (parse_score_reason(reason, &other, &level, &mchar, &amulet)) {
        /* Keep the literal legacy English reason when viewing in English. */
        if (rogue_lang_is_japanese || !strncmp(reason, "@RC2:", 5)) {
            format_score_reason(translated, sizeof(translated), other, level, mchar, amulet);
            reason = translated;
        }
    } else if (!strncmp(reason, "@RC2:", 5)) {
        reason = JSTR("死因不明", "unknown cause");
    }
    /* The score table's display buffer is 160 bytes. Leave a valid UTF-8
     * boundary even if a damaged legacy record contains a long name. */
    if (name_len > 64) name_len = 64;
    snprintf(buf, 160, "%.15s%.*s: ", score, name_len, name);
    utf8_copy(buf+strlen(buf), reason, 160-strlen(buf));
}


void
center(short row, char *buf)
{
	short margin;

	margin = (DCOLS - utf8_display_width(buf)) / 2;
	if (margin < 0) margin = 0;
	utf8_draw(row, margin, buf, DCOLS - 1 - margin);
}

void
sf_error(void)
{
	message("", 1);
	clean_up(JSTR("得点ファイルが正しくありません。", "sorry, score file is out of order"));
}
