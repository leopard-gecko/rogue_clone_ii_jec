/*
 * save.c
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
#include <stdint.h>
#include <stddef.h>
#include "rogue.h"
#ifdef _WIN32
#define fopen rc2_win_fopen
#endif

short write_failed = 0;

#ifndef SAVEFILE
#define SAVEFILE ""
#endif

#define FILE_PATH_LENGTH 256

char *save_file = SAVEFILE;

char *
expand_file_name(char *sfile, char *name_buffer)
{
    if (sfile[0] == '~') {
        const char *home = md_getenv("HOME");
        size_t n, rest;
        if (!home || !*home) return NULL;
        n = strlen(home);
        rest = strlen(sfile + 1);
        if (n >= FILE_PATH_LENGTH || rest >= FILE_PATH_LENGTH - n)
            return NULL;
        memcpy(name_buffer, home, n);
        memcpy(name_buffer + n, sfile + 1, rest + 1);
        return name_buffer;
    }
    return sfile;
}

extern boolean detect_monster;
extern short cur_level, max_level;
extern char hunger_str[];
extern char login_name[];
extern short party_room;
extern short party_counter;
extern short foods;
extern boolean is_wood[];
extern short cur_room;
extern boolean being_held;
extern short bear_trap;
extern short halluc;
extern short blind;
extern short confused;
extern short levitate;
extern short haste_self;
extern boolean see_invisible;
extern boolean detect_monster;
extern boolean wizard;
extern boolean score_only;
extern short m_moves;

extern boolean msg_cleared;

void
save_game(void)
{
	char fname[FILE_PATH_LENGTH];

	if (!get_input_line(JSTR("ファイル名は？", "file name?"), save_file, fname, sizeof(fname),
			JSTR("ゲームはセーブされませんでした。", "game not saved"),
			0, 1)) {
		return;
	}
	check_message();
	message(fname, 0);
	save_into_file(fname);
}

/* The historical ten-second grace period is stored in rogue_time.
 * Normalize the carry without changing the on-disk layout; older saves
 * can contain seconds 60..69.  Both platform layers use tm_year. */
static void
normalize_save_time(struct rogue_time *t)
{
	static const short days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
	int year, last_day;
	if (t->second < 60 || t->second > 69 || t->month < 1 || t->month > 12 ||
	    t->day < 1 || t->day > 31 || t->hour < 0 || t->hour > 23 ||
	    t->minute < 0 || t->minute > 59) return;
	year = t->year + 1900;
	last_day = days[t->month - 1];
	if (t->month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
		last_day++;
	if (t->day > last_day) return;
	t->second -= 60;
	if (++t->minute < 60) return;
	t->minute = 0;
	if (++t->hour < 24) return;
	t->hour = 0;
	if (++t->day <= last_day) return;
	t->day = 1;
	if (++t->month <= 12) return;
	t->month = 1;
	++t->year;
}

void
save_into_file(char *sfile)
{
	FILE *fp;
	int file_id;
	char name_buffer[FILE_PATH_LENGTH];
	struct rogue_time rt_buf;

	sfile = expand_file_name(sfile, name_buffer);
	if (!sfile || (fp = fopen(sfile, "wb")) == NULL) {
		message(JSTR("セーブファイルにアクセスできません。", "problem accessing the save file"), 0);
		return;
	}
	if ((file_id = md_get_file_id(sfile)) == -1) {
		fclose(fp);
		message(JSTR("セーブファイルにアクセスできません。", "problem accessing the save file"), 0);
		return;
	}
	md_ignore_signals();
	write_failed = 0;
	(void) xxx(1);
	r_write(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_write(fp, (char *) &cur_level, sizeof(cur_level));
	r_write(fp, (char *) &max_level, sizeof(max_level));
	write_string(hunger_str, fp);
	write_string(login_name, fp);
	r_write(fp, (char *) &party_room, sizeof(party_room));
	r_write(fp, (char *) &party_counter, sizeof(party_counter));
	write_pack(&level_monsters, fp);
	write_pack(&level_objects, fp);
	r_write(fp, (char *) &file_id, sizeof(file_id));
	rw_dungeon(fp, 1);
	r_write(fp, (char *) &foods, sizeof(foods));
	{
		fighter snapshot = rogue;
		snapshot.armor = snapshot.weapon = snapshot.left_ring = snapshot.right_ring = NULL;
		snapshot.pack.damage = NULL;
		snapshot.pack.next_object = NULL;
		r_write(fp, (char *) &snapshot, sizeof(fighter));
	}
	write_pack(&rogue.pack, fp);
	rw_id(id_potions, fp, POTIONS, 1);
	rw_id(id_scrolls, fp, SCROLS, 1);
	rw_id(id_wands, fp, WANDS, 1);
	rw_id(id_rings, fp, RINGS, 1);
	r_write(fp, (char *) traps, (MAX_TRAPS * sizeof(trap)));
	r_write(fp, (char *) is_wood, (WANDS * sizeof(boolean)));
	r_write(fp, (char *) &cur_room, sizeof(cur_room));
	rw_rooms(fp, 1);
	r_write(fp, (char *) &being_held, sizeof(being_held));
	r_write(fp, (char *) &bear_trap, sizeof(bear_trap));
	r_write(fp, (char *) &halluc, sizeof(halluc));
	r_write(fp, (char *) &blind, sizeof(blind));
	r_write(fp, (char *) &confused, sizeof(confused));
	r_write(fp, (char *) &levitate, sizeof(levitate));
	r_write(fp, (char *) &haste_self, sizeof(haste_self));
	r_write(fp, (char *) &see_invisible, sizeof(see_invisible));
	r_write(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_write(fp, (char *) &wizard, sizeof(wizard));
	r_write(fp, (char *) &score_only, sizeof(score_only));
	r_write(fp, (char *) &m_moves, sizeof(m_moves));
	md_gct(&rt_buf);
	rt_buf.second += 10;		/* allow for some processing time */
	normalize_save_time(&rt_buf);
	r_write(fp, (char *) &rt_buf, sizeof(rt_buf));
	if (fclose(fp) != 0) write_failed = 1;

	if (write_failed) {
		(void) md_df(sfile);	/* delete file */
		md_heed_signals();
		message(JSTR("ゲームはセーブされませんでした。", "game not saved"), 0);
	} else {
		clean_up("");
	}
}

void
restore(char *fname)
{
	FILE *fp;
	struct rogue_time saved_time, mod_time;
	char buf[4];
	char tbuf[40];
	char name_buffer[FILE_PATH_LENGTH];
	int new_file_id, saved_file_id;

	fname = expand_file_name(fname, name_buffer);
	if (	!fname || ((new_file_id = md_get_file_id(fname)) == -1) ||
			((fp = fopen(fname, "rb")) == NULL)) {
		clean_up(JSTR("ファイルを開けません。", "cannot open file"));
	}
	if (md_link_count(fname) > 1) {
		clean_up(JSTR("ファイルにリンクがあります。", "file has link"));
	}
	(void) xxx(1);
	r_read(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_read(fp, (char *) &cur_level, sizeof(cur_level));
	r_read(fp, (char *) &max_level, sizeof(max_level));
	read_string(hunger_str, 8, fp);

	(void) strcpy(tbuf, login_name);
	read_string(login_name, 30, fp);
	if (strcmp(tbuf, login_name)) {
		clean_up(JSTR("元のプレイヤーではありません。", "you're not the original player"));
	}

	r_read(fp, (char *) &party_room, sizeof(party_room));
	r_read(fp, (char *) &party_counter, sizeof(party_counter));
	read_pack(&level_monsters, fp, 0);
	read_pack(&level_objects, fp, 0);
	r_read(fp, (char *) &saved_file_id, sizeof(saved_file_id));
	if (new_file_id != saved_file_id) {
		clean_up(JSTR("保存されたゲームのファイルが一致しません。", "sorry, saved game is not in the same file"));
	}
	rw_dungeon(fp, 0);
	r_read(fp, (char *) &foods, sizeof(foods));
	r_read(fp, (char *) &rogue, sizeof(fighter));
	rogue.armor = rogue.weapon = rogue.left_ring = rogue.right_ring = NULL;
	rogue.pack.damage = NULL;
	rogue.pack.next_object = NULL;
	read_pack(&rogue.pack, fp, 1);
	rw_id(id_potions, fp, POTIONS, 0);
	rw_id(id_scrolls, fp, SCROLS, 0);
	rw_id(id_wands, fp, WANDS, 0);
	rw_id(id_rings, fp, RINGS, 0);
	r_read(fp, (char *) traps, (MAX_TRAPS * sizeof(trap)));
	r_read(fp, (char *) is_wood, (WANDS * sizeof(boolean)));
	r_read(fp, (char *) &cur_room, sizeof(cur_room));
	rw_rooms(fp, 0);
	r_read(fp, (char *) &being_held, sizeof(being_held));
	r_read(fp, (char *) &bear_trap, sizeof(bear_trap));
	r_read(fp, (char *) &halluc, sizeof(halluc));
	r_read(fp, (char *) &blind, sizeof(blind));
	r_read(fp, (char *) &confused, sizeof(confused));
	r_read(fp, (char *) &levitate, sizeof(levitate));
	r_read(fp, (char *) &haste_self, sizeof(haste_self));
	r_read(fp, (char *) &see_invisible, sizeof(see_invisible));
	r_read(fp, (char *) &detect_monster, sizeof(detect_monster));
	r_read(fp, (char *) &wizard, sizeof(wizard));
	r_read(fp, (char *) &score_only, sizeof(score_only));
	r_read(fp, (char *) &m_moves, sizeof(m_moves));
	r_read(fp, (char *) &saved_time, sizeof(saved_time));

	if (fread(buf, sizeof(char), 1, fp) > 0) {
		clear();
		clean_up(JSTR("ファイルに余分な文字があります。", "extra characters in file"));
	}

	if (ferror(fp)) clean_up(JSTR("読み込みに失敗しました。", "read() failed, don't know why"));
	md_gfmt(fname, &mod_time);	/* get file modification time */

	if (has_been_touched(&saved_time, &mod_time)) {
		clear();
		clean_up(JSTR("ファイルが変更されています。", "sorry, file has been touched"));
	}
	/* Win32 cannot normally unlink an open CRT file. Close only after
	 * all validity checks have passed; do not delete on read failure. */
	if (fclose(fp) != 0) clean_up(JSTR("読み込みに失敗しました。", "read() failed, don't know why"));
	if ((!wizard) && !md_df(fname)) {
		clean_up(JSTR("ファイルを削除できません。", "cannot delete file"));
	}
	/* The old screen record is byte-oriented; row zero is only a transient
	 * message, never dungeon state. Do not restore UTF-8 as single cells. */
	move(0, 0);
	clrtoeol();
	msg_cleared = 1;
	ring_stats(0);
	rogue_apply_language();
	print_stats(STAT_ALL | STAT_REDRAW);
}

/* Stable damage codes within the existing pointer-sized record slot. */
#define DAMAGE_CODE_BASE ((uintptr_t)0x52433200U)
static char *const weapon_damage[WEAPONS] = {
	"1d1", "1d1", "1d2", "1d3", "1d4", "2d3", "3d4", "4d5"
};

void
write_pack(object *pack, FILE *fp)
{
	object t;
	boolean monsters = (pack == &level_monsters);

	while ((pack = pack->next_object)) {
		/* Persist a stable marker, never a process address. */
		uintptr_t code = 0;
		t = *pack;
		if (!monsters && pack->what_is == WEAPON) {
			int k;
			for (k = 0; k < WEAPONS; k++) {
				if (strcmp(pack->damage, weapon_damage[k]) == 0) {
					code = DAMAGE_CODE_BASE + (uintptr_t)k;
					break;
				}
			}
		}
		_Static_assert(sizeof(code) == sizeof(t.damage), "pointer slot size");
		memcpy(&t.damage, &code, sizeof(code));
		t.next_object = NULL;
		r_write(fp, (char *) &t, sizeof(object));
	}
	memset(&t, 0, sizeof(t));
	r_write(fp, (char *) &t, sizeof(object));
}

void
read_pack(object *pack, FILE *fp, boolean is_rogue)
{
	object read_obj, *new_obj;
	boolean monsters = (pack == &level_monsters);

	for (;;) {
		r_read(fp, (char *) &read_obj, sizeof(object));
		if (read_obj.ichar == 0) {
			pack->next_object = (object *) 0;
			break;
		}
		/* Raw pointer values from an earlier process are not valid. */
		uintptr_t code;
		memcpy(&code, &read_obj.damage, sizeof(code));
		if (monsters) {
			if (read_obj.m_char < 'A' || read_obj.m_char > 'Z')
				clean_up(JSTR("保存された怪物のデータが不正です。", "invalid saved monster"));
			read_obj.damage = mon_tab[read_obj.m_char - 'A'].damage;
		} else if (read_obj.what_is == WEAPON) {
			if (read_obj.which_kind >= WEAPONS) clean_up(JSTR("保存された武器のデータが不正です。", "invalid saved weapon"));
			read_obj.damage = weapon_damage[read_obj.which_kind];
			if (code >= DAMAGE_CODE_BASE && code - DAMAGE_CODE_BASE < WEAPONS) {
				read_obj.damage = weapon_damage[code - DAMAGE_CODE_BASE];
			} else if (read_obj.which_kind == BOW && !read_obj.picked_up &&
			           read_obj.hit_enchant == 1 && read_obj.d_enchant == 0) {
				/* Best-effort recovery of the initial bow from older saves. */
				read_obj.damage = "1d2";
			}
		} else {
			read_obj.damage = "1d1";
		}
		read_obj.next_object = NULL;
		new_obj = alloc_object();
		*new_obj = read_obj;
		if (is_rogue) {
			if (new_obj->in_use_flags & BEING_WORN) {
					do_wear(new_obj);
			} else if (new_obj->in_use_flags & BEING_WIELDED) {
					do_wield(new_obj);
			} else if (new_obj->in_use_flags & (ON_EITHER_HAND)) {
				do_put_on(new_obj,
					((new_obj->in_use_flags & ON_LEFT_HAND) ? 1 : 0));
			}
		}
		pack->next_object = new_obj;
		pack = new_obj;
	}
}

void
rw_dungeon(FILE *fp, boolean rw)
{
	short i, j;
	char buf[DCOLS];

	for (i = 0; i < DROWS; i++) {
		if (rw) {
			r_write(fp, (char *) dungeon[i], (DCOLS * sizeof(dungeon[0][0])));
			for (j = 0; j < DCOLS; j++) {
				buf[j] = (i == 0 || (i == DROWS - 1 && rogue_lang_is_japanese))
					? ' ' : rogue_mvinch(i, j);
			}
			r_write(fp, buf, DCOLS);
		} else {
			r_read(fp, (char *) dungeon[i], (DCOLS * sizeof(dungeon[0][0])));
			r_read(fp, buf, DCOLS);
			for (j = 0; j < DCOLS; j++) {
				mvaddch(i, j, (i == 0 || i == DROWS - 1) ? ' ' : (unsigned char)buf[j]);
			}
		}
	}
}

void
rw_id(struct id id_table[], FILE *fp, int n, boolean wr)
{
	short i;

	for (i = 0; i < n; i++) {
		if (wr) {
			r_write(fp, (char *) &(id_table[i].value), sizeof(short));
			r_write(fp, (char *) &(id_table[i].id_status),
				sizeof(unsigned short));
			write_string(id_table[i].title, fp);
		} else {
			r_read(fp, (char *) &(id_table[i].value), sizeof(short));
			r_read(fp, (char *) &(id_table[i].id_status),
				sizeof(unsigned short));
			read_string(id_table[i].title, DCOLS, fp);
			/* Correct the original gem typo in old saves, but preserve user labels. */
			if (id_table == id_rings && id_table[i].id_status != CALLED &&
			    !strcmp(id_table[i].title, "lapi-lazuli ")) {
				strcpy(id_table[i].title, "lapis-lazuli ");
			}
		}
	}
}

void
write_string(char *s, FILE *fp)
{
	short n;
	char encoded[DCOLS];
	size_t len = strlen(s) + 1;

	if (len > sizeof(encoded)) {
		write_failed = 1;
		return;
	}
	n = (short) len;
	memcpy(encoded, s, len);
	xxxx(encoded, n);
	r_write(fp, (char *) &n, sizeof(short));
	r_write(fp, encoded, len);
}

void
read_string(char *s, size_t capacity, FILE *fp)
{
	short n;

	r_read(fp, (char *) &n, sizeof(short));
	if (n <= 0 || (size_t)n > capacity) {
		clean_up(JSTR("保存された文字列の長さが不正です。", "invalid saved string length"));
	}
	r_read(fp, s, (size_t)n);
	xxxx(s, n);
	if (s[n-1] != 0) clean_up(JSTR("保存された文字列が不正です。", "invalid saved string"));
}

void
rw_rooms(FILE *fp, boolean rw)
{
	short i;

	for (i = 0; i < MAXROOMS; i++) {
		rw ? r_write(fp, (char *) (rooms + i), sizeof(room)) :
			r_read(fp, (char *) (rooms + i), sizeof(room));
	}
}

void
r_read(FILE *fp, char *buf, size_t n)
{
	if (fread(buf, sizeof(char), n, fp) != n) {
		clean_up(JSTR("読み込みに失敗しました。", "read() failed, don't know why"));
	}
}

void
r_write(FILE *fp, char *buf, size_t n)
{
	if (!write_failed) {
		if (fwrite(buf, sizeof(char), n, fp) != n) {
			message(JSTR("書き込みに失敗しました。", "write() failed, don't know why"), 0);
			sound_bell();
			write_failed = 1;
		}
	}
}

boolean
has_been_touched(struct rogue_time *saved_time, struct rogue_time *mod_time)
{
	struct rogue_time normalized = *saved_time;
	normalize_save_time(&normalized);
	saved_time = &normalized;
	if (saved_time->year < mod_time->year) {
		return(1);
	} else if (saved_time->year > mod_time->year) {
		return(0);
	}
	if (saved_time->month < mod_time->month) {
		return(1);
	} else if (saved_time->month > mod_time->month) {
		return(0);
	}
	if (saved_time->day < mod_time->day) {
		return(1);
	} else if (saved_time->day > mod_time->day) {
		return(0);
	}
	if (saved_time->hour < mod_time->hour) {
		return(1);
	} else if (saved_time->hour > mod_time->hour) {
		return(0);
	}
	if (saved_time->minute < mod_time->minute) {
		return(1);
	} else if (saved_time->minute > mod_time->minute) {
		return(0);
	}
	if (saved_time->second < mod_time->second) {
		return(1);
	}
	return(0);
}
