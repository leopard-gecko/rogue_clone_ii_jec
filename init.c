/*
 * init.c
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
#include <locale.h>
#ifndef _WIN32
#include <langinfo.h>
#include <strings.h>
#endif
#include "rogue.h"

char login_name[30];
char *nick_name = "";
char *rest_file = 0;
boolean cant_int = 0, did_int = 0, score_only, init_curses = 0;
boolean save_is_interactive = 1;
boolean ask_quit = 1, show_skull = 1;
#ifndef ERRORFILE
#define ERRORFILE "rogue.esave"
#endif

char *error_file = ERRORFILE;
char *byebye_string = "Okay, bye bye!";

extern char *fruit;
extern char *save_file;
extern short party_room, party_counter;
extern boolean jump;

/* The bilingual prompt must be readable even in an ASCII C locale.
 * Change only LC_CTYPE, preserving the user's language/locale preference. */
static void
init_text_locale(void)
{
#ifdef _WIN32
    (void) setlocale(LC_ALL, ".UTF-8");
#else
    const char *codeset;
    (void) setlocale(LC_ALL, "");
    codeset = nl_langinfo(CODESET);
    if (strcasecmp(codeset, "UTF-8") && strcasecmp(codeset, "UTF8")) {
        if (!setlocale(LC_CTYPE, "C.UTF-8"))
            (void) setlocale(LC_CTYPE, "UTF-8");
    }
#endif
}

static void
select_option_language(const char *options)
{
    const char *p = options;
    while (p && *p) {
        while (*p == ' ') ++p;
        if (!strncmp(p, "language=", 9))
            (void)rogue_set_initial_language(p + 9);
        p = strchr(p, ',');
        if (p) ++p;
    }
}

int
init(int argc, char *argv[])
{
	char *pn;
	int seed;

	init_id_title_buffers();
	init_text_locale();
	rogue_detect_language();
#ifdef _WIN32
    /* Select the requested language even if Unicode argv setup fails. */
    {
        char *options = md_getenv("ROGUEOPTS");
        select_option_language(options);
        free(options);
    }
	rc2_win_start(&argc, &argv);
#endif
	do_args(argc, argv);
	do_opts();
	rogue_apply_language();

	pn = md_gln();
	if ((!pn) || (strlen(pn) >= 30)) {
		clean_up(JSTR("ちょっと、あなたは誰？", "Hey!  Who are you?"));
	}
	(void) strcpy(login_name, pn);

	if (!score_only && !rest_file) {
#ifdef _WIN32
        char greeting[256];
        snprintf(greeting, sizeof(greeting), JSTR("やあ、%s。 ダンジョンを掘っている間、ちょっと待っててね...",
            "Hello %s, just a moment while I dig the dungeon..."), nick_name[0] ? nick_name : login_name);
        rc2_win_write(stdout, greeting);
#else
		printf(JSTR("やあ、%s。 ダンジョンを掘っている間、ちょっと待っててね...",
		    "Hello %s, just a moment while I dig the dungeon..."),
		((nick_name[0]) ? nick_name : login_name));
#endif
		fflush(stdout);
		md_sleep(ROGUE_STARTUP_DELAY_SECS);
	}

	initscr();
	init_curses = 1;
#ifdef _WIN32
    /* Synchronize curses only after a direct-launch VT resize request. */
    if (rc2_win_resize_retry()) (void)resize_term(0, 0);
#endif
	if ((LINES < DROWS) || (COLS < DCOLS)) {
		clean_up(JSTR("画面の大きさは24x80にしましょう。", "must be played on 24 x 80 screen"));
	}
	start_window();

	md_heed_signals();

	if (score_only) {
		put_scores((object *) 0, 0);
	}
	seed = md_gseed();
	(void) srrandom(seed);
	if (rest_file) {
		restore(rest_file);
		return(1);
	}
	mix_colors();
	get_wand_and_ring_materials();
	make_scroll_titles();

	level_objects.next_object = 0;
	level_monsters.next_monster = 0;
	player_init();
	party_counter = get_rand(1, PARTY_TIME);
	ring_stats(0);
	return(0);
}

void
player_init(void)
{
	object *obj;

	rogue.pack.next_object = 0;

	obj = alloc_object();
	get_food(obj, 1);
	(void) add_to_pack(obj, &rogue.pack, 1);

	obj = alloc_object();		/* initial armor */
	obj->what_is = ARMOR;
	obj->which_kind = RINGMAIL;
	obj->class = RINGMAIL+2;
	obj->is_protected = 0;
	obj->d_enchant = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);
	do_wear(obj);

	obj = alloc_object();		/* initial weapons */
	obj->what_is = WEAPON;
	obj->which_kind = MACE;
	obj->damage = "2d3";
	obj->hit_enchant = obj->d_enchant = 1;
	obj->identified = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);
	do_wield(obj);

	obj = alloc_object();
	obj->what_is = WEAPON;
	obj->which_kind = BOW;
	obj->damage = "1d2";
	obj->hit_enchant = 1;
	obj->d_enchant = 0;
	obj->identified = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);

	obj = alloc_object();
	obj->what_is = WEAPON;
	obj->which_kind = ARROW;
	obj->quantity = get_rand(25, 35);
	obj->damage = "1d2";
	obj->hit_enchant = 0;
	obj->d_enchant = 0;
	obj->identified = 1;
	(void) add_to_pack(obj, &rogue.pack, 1);
}

_Noreturn void
clean_up(char *estr)
{
	if (save_is_interactive) {
		if (init_curses) {
			move(DROWS-1, 0);
			refresh();
			stop_window();
		}
#ifdef _WIN32
        rc2_win_write(stdout, "\n");
        rc2_win_write(stdout, estr);
        rc2_win_write(stdout, "\n");
#else
        printf("\n%s\n", estr);
#endif
	}
	md_exit(0);
}

void
start_window(void)
{
	cbreak();
	noecho();
#ifndef BAD_NONL
	nonl();
#endif /* BAD_NONL */
	md_control_keybord(0);
}

void
stop_window(void)
{
	endwin();
#ifdef _WIN32
    init_curses = 0;
    rc2_win_cursor_restore();
#endif
	md_control_keybord(1);
}

void
byebye(void)
{
	md_ignore_signals();
	if (ask_quit) {
		quit(1);
	} else {
		clean_up(byebye_string);
	}
	md_heed_signals();
}

void
onintr(void)
{
	md_ignore_signals();
	if (cant_int) {
		did_int = 1;
	} else {
		check_message();
		message(JSTR("割り込みがあった。", "interrupt"), 1);
	}
	md_heed_signals();
}

void
error_save(void)
{
	save_is_interactive = 0;
	save_into_file(error_file);
	clean_up("");
}

void
do_args(int argc, char *argv[])
{
	short i, j;

	for (i = 1; i < argc; i++) {
		if (argv[i][0] == '-') {
			for (j = 1; argv[i][j]; j++) {
				switch(argv[i][j]) {
				case 's':
					score_only = 1;
					break;
				}
			}
		} else {
			rest_file = argv[i];
		}
	}
}

void
do_opts(void)
{
	char *eptr;

	if ((eptr = md_getenv("ROGUEOPTS"))) {
        /* Resolve the language before validating any other option. */
        select_option_language(eptr);
		for (;;) {
			while ((*eptr) == ' ') {
				eptr++;
			}
			if (!(*eptr)) {
				break;
			}
			if (!strncmp(eptr, "fruit=", 6)) {
				eptr += 6;
				env_get_value(&fruit, eptr, 30, 1, 1);
			} else if (!strncmp(eptr, "language=", 9)) {
				eptr += 9;
                /* Already handled by select_option_language(). */
			} else if (!strncmp(eptr, "file=", 5)) {
				eptr += 5;
				env_get_value(&save_file, eptr, 253, 0, 0);
			} else if (!strncmp(eptr, "nojump", 6)) {
				jump = 0;
			} else if (!strncmp(eptr, "name=", 5)) {
				eptr += 5;
				env_get_value(&nick_name, eptr, 29, 0, 1);
			} else if (!strncmp(eptr, "noaskquit", 9)) {
				ask_quit = 0;
			} else if (!strncmp(eptr, "noskull", 5) ||
					!strncmp(eptr,"notomb", 6)) {
				show_skull = 0;
			}
			while ((*eptr) && (*eptr != ',')) {
				eptr++;
			}
			if (!(*(eptr++))) {
				break;
			}
		}
	}
}

void
env_get_value(char **s, const char *e, size_t limit, boolean add_blank, boolean score_text)
{
    size_t i, n = 0;
    while (n < limit && e[n] && e[n] != ',') ++n;
    if (!score_text && e[n] && e[n] != ',')
        clean_up(JSTR("ROGUEOPTSで指定されたファイル名が長すぎます。", "ROGUEOPTS file path is too long"));
    {
        size_t valid = (size_t)utf8_safe_len(e, (int)n);
        if (!score_text && valid != n) clean_up(JSTR("セーブファイル名が正しいUTF-8ではありません。", "invalid UTF-8 save file path"));
        n = valid;
    }
    if (!(*s = md_malloc(n + (add_blank ? 2 : 1))))
        clean_up(JSTR("メモリが足りません。", "cannot alloc() memory"));
    for (i = 0; i < n; ++i)
        (*s)[i] = (score_text && e[i] == ':') ? ';' : e[i];
    if (add_blank) (*s)[n++] = ' ';
    (*s)[n] = 0;
}
