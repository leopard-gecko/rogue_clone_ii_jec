/*
 * object.h
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  This notice shall not be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#define boolean char

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#endif
#include <time.h>

#ifdef _WIN32
#include "windows/filedefs.win.h"
#include "windows/rogue_windows.h"
#else
#include "filedefs.h"
#endif
#include "jec/unicode_text.h"
#include "jec/language.h"

#define NOTHING		((unsigned short)     0)
#define OBJECT		((unsigned short)    01)
#define MONSTER		((unsigned short)    02)
#define STAIRS		((unsigned short)    04)
#define HORWALL		((unsigned short)   010)
#define VERTWALL	((unsigned short)   020)
#define DOOR		((unsigned short)   040)
#define FLOOR		((unsigned short)  0100)
#define TUNNEL		((unsigned short)  0200)
#define TRAP		((unsigned short)  0400)
#define HIDDEN		((unsigned short) 01000)

#define ARMOR		((unsigned short)   01)
#define WEAPON		((unsigned short)   02)
#define SCROL		((unsigned short)   04)
#define POTION		((unsigned short)  010)
#define GOLD		((unsigned short)  020)
#define FOOD		((unsigned short)  040)
#define WAND		((unsigned short) 0100)
#define RING		((unsigned short) 0200)
#define AMULET		((unsigned short) 0400)
#define ALL_OBJECTS	((unsigned short) 0777)

#define LEATHER 0
#define RINGMAIL 1
#define SCALE 2
#define CHAIN 3
#define BANDED 4
#define SPLINT 5
#define PLATE 6
#define ARMORS 7

#define BOW 0
#define DART 1
#define ARROW 2
#define DAGGER 3
#define SHURIKEN 4
#define MACE 5
#define LONG_SWORD 6
#define TWO_HANDED_SWORD 7
#define WEAPONS 8

#define MAX_PACK_COUNT 24

#define PROTECT_ARMOR 0
#define HOLD_MONSTER 1
#define ENCH_WEAPON 2
#define ENCH_ARMOR 3
#define IDENTIFY 4
#define TELEPORT 5
#define SLEEP 6
#define SCARE_MONSTER 7
#define REMOVE_CURSE 8
#define CREATE_MONSTER 9
#define AGGRAVATE_MONSTER 10
#define MAGIC_MAPPING 11
#define SCROLS 12

#define INCREASE_STRENGTH 0
#define RESTORE_STRENGTH 1
#define HEALING 2
#define EXTRA_HEALING 3
#define POISON 4
#define RAISE_LEVEL 5
#define BLINDNESS 6
#define HALLUCINATION 7
#define DETECT_MONSTER 8
#define DETECT_OBJECTS 9
#define CONFUSION 10
#define LEVITATION 11
#define HASTE_SELF 12
#define SEE_INVISIBLE 13
#define POTIONS 14

#define TELE_AWAY 0
#define SLOW_MONSTER 1
#define CONFUSE_MONSTER 2
#define INVISIBILITY 3
#define POLYMORPH 4
#define HASTE_MONSTER 5
#define PUT_TO_SLEEP 6
#define MAGIC_MISSILE 7
#define CANCELLATION 8
#define DO_NOTHING 9
#define WANDS 10

#define STEALTH 0
#define R_TELEPORT 1
#define REGENERATION 2
#define SLOW_DIGEST 3
#define ADD_STRENGTH 4
#define SUSTAIN_STRENGTH 5
#define DEXTERITY 6
#define ADORNMENT 7
#define R_SEE_INVISIBLE 8
#define MAINTAIN_ARMOR 9
#define SEARCHING 10
#define RINGS 11

#define RATION 0
#define FRUIT 1

#define NOT_USED		((unsigned short)   0)
#define BEING_WIELDED	((unsigned short)  01)
#define BEING_WORN		((unsigned short)  02)
#define ON_LEFT_HAND	((unsigned short)  04)
#define ON_RIGHT_HAND	((unsigned short) 010)
#define ON_EITHER_HAND	((unsigned short) 014)
#define BEING_USED		((unsigned short) 017)

#define NO_TRAP -1
#define TRAP_DOOR 0
#define BEAR_TRAP 1
#define TELE_TRAP 2
#define DART_TRAP 3
#define SLEEPING_GAS_TRAP 4
#define RUST_TRAP 5
#define TRAPS 6

#define STEALTH_FACTOR 3
#define R_TELE_PERCENT 8

#define UNIDENTIFIED ((unsigned short) 00)	/* MUST BE ZERO! */
#define IDENTIFIED ((unsigned short) 01)
#define CALLED ((unsigned short) 02)

#define DROWS 24
#define DCOLS 80
#define MAX_TITLE_LENGTH 30
#define MORE JSTR(" --続く-- ", "-more-")
#define MAXSYLLABLES 40
#define MAX_METAL 14
#define WAND_MATERIALS 30
#define GEMS 14

#define GOLD_PERCENT 46

struct id {
	short value;
	char *title;
	char *real;
	unsigned short id_status;
};

/* The following #defines provide more meaningful names for some of the
 * struct object fields that are used for monsters.  This, since each monster
 * and object (scrolls, potions, etc) are represented by a struct object.
 * Ideally, this should be handled by some kind of union structure.
 */

#define m_damage damage
#define hp_to_kill quantity
#define m_char ichar
#define first_level is_protected
#define last_level is_cursed
#define m_hit_chance class
#define stationary_damage identified
#define drop_percent which_kind
#define trail_char d_enchant
#define slowed_toggle quiver
#define moves_confused hit_enchant
#define nap_length picked_up
#define disguise what_is
#define next_monster next_object

struct obj {				/* comment is monster meaning */
	unsigned long m_flags;	/* monster flags */
	char *damage;			/* damage it does */
	short quantity;			/* hit points to kill */
	short ichar;			/* 'A' is for aquatar */
	short kill_exp;			/* exp for killing it */
	short is_protected;		/* level starts */
	short is_cursed;		/* level ends */
	short class;			/* chance of hitting you */
	short identified;		/* 'F' damage, 1,2,3... */
	unsigned short which_kind; /* item carry/drop % */
	short o_row, o_col, o;	/* o is how many times stuck at o_row, o_col */
	short row, col;			/* current row, col */
	short d_enchant;		/* room char when detect_monster */
	short quiver;			/* monster slowed toggle */
	short trow, tcol;		/* target row, col */
	short hit_enchant;		/* how many moves is confused */
	unsigned short what_is;	/* imitator's charactor (?!%: */
	short picked_up;		/* sleep from wand of sleep */
	unsigned short in_use_flags;
	struct obj *next_object;	/* next monster */
};

typedef struct obj object;

#define INIT_HP 12

struct fight {
	object *armor;
	object *weapon;
	object *left_ring, *right_ring;
	short hp_current;
	short hp_max;
	short str_current;
	short str_max;
	object pack;
	long gold;
	short exp;
	long exp_points;
	short row, col;
	short fchar;
	short moves_left;
};

typedef struct fight fighter;

struct dr {
	short oth_room;
	short oth_row,
	      oth_col;
	short door_row,
		  door_col;
};

typedef struct dr door;

struct rm {
	char bottom_row, right_col, left_col, top_row;
	door doors[4];
	unsigned short is_room;
};

typedef struct rm room;

#define MAXROOMS 9
#define BIG_ROOM 10

#define NO_ROOM -1

#define PASSAGE -3		/* cur_room value */

#define AMULET_LEVEL 26

#define R_NOTHING	((unsigned short) 01)
#define R_ROOM		((unsigned short) 02)
#define R_MAZE		((unsigned short) 04)
#define R_DEADEND	((unsigned short) 010)
#define R_CROSS		((unsigned short) 020)

#define MAX_EXP_LEVEL 21
#define MAX_EXP 10000000L
#define MAX_GOLD 900000
#define MAX_ARMOR 99
#define MAX_HP 800
#define MAX_STRENGTH 99
#define LAST_DUNGEON 99

#define STAT_LEVEL 01
#define STAT_GOLD 02
#define STAT_HP 04
#define STAT_STRENGTH 010
#define STAT_ARMOR 020
#define STAT_EXP 040
#define STAT_HUNGER 0100
#define STAT_LABEL 0200
#define STAT_ALL 0377
#define STAT_REDRAW 0400 /* redraw labels without modifying game state */

#define PARTY_TIME 10	/* one party somewhere in each 10 level span */

#define MAX_TRAPS 10	/* maximum traps per level */

#define HIDE_PERCENT 12

struct tr {
	short trap_type;
	short trap_row, trap_col;
};

typedef struct tr trap;

extern fighter rogue;
extern room rooms[];
extern trap traps[];
extern unsigned short dungeon[DROWS][DCOLS];
extern object level_objects;

extern struct id id_scrolls[];
extern struct id id_potions[];
extern struct id id_wands[];
extern struct id id_rings[];
extern struct id id_weapons[];
extern struct id id_armors[];

extern object mon_tab[];
extern object level_monsters;

#define MONSTERS 26

#define HASTED					01L
#define SLOWED					02L
#define INVISIBLE				04L
#define ASLEEP				   010L
#define WAKENS				   020L
#define WANDERS				   040L
#define FLIES				  0100L
#define FLITS				  0200L
#define CAN_FLIT			  0400L		/* can, but usually doesn't, flit */
#define CONFUSED	 		 01000L
#define RUSTS				 02000L
#define HOLDS				 04000L
#define FREEZES				010000L
#define STEALS_GOLD			020000L
#define STEALS_ITEM			040000L
#define STINGS			   0100000L
#define DRAINS_LIFE		   0200000L
#define DROPS_LEVEL		   0400000L
#define SEEKS_GOLD		  01000000L
#define FREEZING_ROGUE	  02000000L
#define RUST_VANISHED	  04000000L
#define CONFUSES		 010000000L
#define IMITATES		 020000000L
#define FLAMES			 040000000L
#define STATIONARY		0100000000L		/* damage will be 1,2,3,... */
#define NAPPING			0200000000L		/* can't wake up for a while */
#define ALREADY_MOVED	0400000000L

#define SPECIAL_HIT		(RUSTS|HOLDS|FREEZES|STEALS_GOLD|STEALS_ITEM|STINGS|DRAINS_LIFE|DROPS_LEVEL)

#define WAKE_PERCENT 45
#define FLIT_PERCENT 33
#define PARTY_WAKE_PERCENT 75

#define HYPOTHERMIA 1
#define STARVATION 2
#define POISON_DART 3
#define QUIT 4
#define WIN 5

#define UPWARD 0
#define UPRIGHT 1
#define RIGHT 2
#define RIGHTDOWN 3
#define DOWN 4
#define DOWNLEFT 5
#define LEFT 6
#define LEFTUP 7
#define DIRS 8

#define ROW1 7
#define ROW2 15

#define COL1 26
#define COL2 52

#define MOVED 0
#define MOVE_FAILED -1
#define STOPPED_ON_SOMETHING -2
#define CANCEL '\033'
#define LIST '*'

#define HUNGRY 300
#define WEAK 150
#define FAINT 20
#define STARVE 0

#define MIN_ROW 1

#define ROGUE_STARTUP_DELAY_SECS 1
#define ROGUE_ANIMATION_DELAY_MSECS 30

struct rogue_time {
	short year;		/* >= 1987 */
	short month;	/* 1 - 12 */
	short day;		/* 1 - 31 */
	short hour;		/* 0 - 23 */
	short minute;	/* 0 - 59 */
	short second;	/* 0 - 59 */
};

/* Typed interfaces for the game and supported system-curses port. */
/* hit.c */
void mon_hit(object *monster, char *other, boolean flame);
void rogue_hit(object *monster, boolean force_hit);
void rogue_damage(short d, object *monster);
int get_damage(char *ds, boolean r);
int get_w_damage(object *obj);
int get_number(char *s);
long lget_number(char *s);
int to_hit(object *obj);
int damage_for_strength(void);
int mon_damage(object *monster, int damage);
void fight(boolean to_the_death);
void get_dir_rc(short dir, short *row, short *col, short allow_off_screen);
int get_hit_chance(object *weapon);
int get_weapon_damage(object *weapon);
/* init.c */
int init(int argc, char *argv[]);
void player_init(void);
_Noreturn void clean_up(char *estr);
void start_window(void);
void stop_window(void);
void byebye(void);
void onintr(void);
void error_save(void);
void do_args(int argc, char *argv[]);
void do_opts(void);
void env_get_value(char **s, const char *e, size_t limit, boolean add_blank, boolean score_text);
/* inventory.c */
void inventory(object *pack, unsigned short mask);
void mix_colors(void);
void make_scroll_titles(void);
void get_desc(object *obj, char *desc);
void get_wand_and_ring_materials(void);
void single_inv(short ichar);
struct id * get_id_table(object *obj);
void inv_armor_weapon(boolean is_weapon);
/* level.c */
void make_level(void);
void make_room(short rn, short r1, short r2, short r3);
int connect_rooms(short room1, short room2);
void clear_level(void);
void put_door(room *rm, short dir, short *row, short *col);
void draw_simple_passage(short row1, short col1, short row2, short col2, short dir);
int same_row(int room1, int room2);
int same_col(int room1, int room2);
void add_mazes(void);
void fill_out_level(void);
void fill_it(int rn, boolean do_rec_de);
void recursive_deadend(short rn, short *offsets, short srow, short scol);
boolean mask_room(short rn, short *row, short *col, unsigned short mask);
void make_maze(short r, short c, short tr, short br, short lc, short rc);
void hide_boxed_passage(short row1, short col1, short row2, short col2, short n);
void put_player(short nr);
int drop_check(void);
int check_up(void);
void add_exp(int e, boolean promotion);
int get_exp_level(long e);
int hp_raise(void);
void show_average_hp(void);
void mix_random_rooms(void);
/* machdep.c */
int md_read_key(void);
void md_slurp(void);
void md_control_keybord(boolean mode);
void md_heed_signals(void);
void md_ignore_signals(void);
int md_get_file_id(char *fname);
int md_link_count(char *fname);
void md_gct(struct rogue_time *rt_buf);
void md_gfmt(char *fname, struct rogue_time *rt_buf);
boolean md_df(char *fname);
char * md_gln(void);
void md_sleep(int nsecs);
void md_delay_ms(int msecs);
char * md_getenv(char *name);
char * md_malloc(int n);
int md_gseed(void);
_Noreturn void md_exit(int status);
void tstp(void);
/* message.c */
void message(char *msg, boolean intrpt);
void remessage(void);
void check_message(void);
int get_input_line(char *prompt, char *insert, char *buf, size_t capacity, char *if_cancelled, boolean add_blank, boolean do_echo);
int rgetchar(void);
void print_stats(int stat_mask);
void pad(char *s, short n);
void save_screen(void);
void sound_bell(void);
boolean is_digit(short ch);
int r_index(char *str, int ch, boolean last);
/* monster.c */
void put_mons(void);
object * gr_monster(object *monster, int mn);
void mv_mons(void);
void party_monsters(int rn, int n);
int gmc_row_col(int row, int col);
int gmc(object *monster);
void mv_monster(object *monster, short row, short col);
int mtry(object *monster, short row, short col);
void move_mon_to(object *monster, short row, short col);
int mon_can_go(object *monster, short row, short col);
void wake_up(object *monster);
void wake_room(short rn, boolean entering, short row, short col);
char * mon_name(object *monster);
int rogue_is_around(int row, int col);
void wanderer(void);
void show_monsters(void);
void create_monster(void);
void put_m_at(short row, short col, object *monster);
void aim_monster(object *monster);
int rogue_can_see(int row, int col);
int move_confused(object *monster);
int flit(object *monster);
int gr_obj_char(void);
int no_room_for_monster(int rn);
void aggravate(void);
boolean mon_sees(object *monster, int row, int col);
void mv_aquatars(void);
/* move.c */
int one_move_rogue(short dirch, short pickup);
void multiple_move_rogue(int dirch);
int is_passable(int row, int col);
int next_to_something(int drow, int dcol);
int can_move(int row1, int col1, int row2, int col2);
void move_onto(void);
boolean is_direction(int c);
boolean check_hunger(boolean messages_only);
boolean reg_move(void);
void rest(int count);
int gr_dir(void);
void heal(void);
/* object.c */
void init_id_title_buffers(void);
void put_objects(void);
void put_gold(void);
void plant_gold(short row, short col, boolean is_maze);
void place_at(object *obj, int row, int col);
object * object_at(object *pack, short row, short col);
object * get_letter_object(int ch);
void free_stuff(object *objlist);
char * name_of(object *obj);
object * gr_object(void);
unsigned short gr_what_is(void);
void gr_scroll(object *obj);
void gr_potion(object *obj);
void gr_weapon(object *obj, int assign_wk);
void gr_armor(object *obj);
void gr_wand(object *obj);
void get_food(object *obj, boolean force_ration);
void put_stairs(void);
int get_armor_class(object *obj);
object * alloc_object(void);
void free_object(object *obj);
void make_party(void);
void show_objects(void);
void put_amulet(void);
void rand_place(object *obj);
void new_object_for_wizard(void);
int next_party(void);
/* pack.c */
object * add_to_pack(object *obj, object *pack, int condense);
void take_from_pack(object *obj, object *pack);
object * pick_up(int row, int col, short *status);
void drop(void);
object * check_duplicate(object *obj, object *pack);
int next_avail_ichar(void);
void wait_for_ack(void);
int pack_letter(char *prompt, unsigned short mask);
void take_off(void);
void wear(void);
void unwear(object *obj);
void do_wear(object *obj);
void wield(void);
void do_wield(object *obj);
void unwield(object *obj);
void call_it(void);
int pack_count(object *new_obj);
boolean mask_pack(object *pack, unsigned short mask);
int is_pack_letter(short *c, unsigned short *mask);
int has_amulet(void);
void kick_into_pack(void);
/* play.c */
void play_level(void);
/* random.c */
void srrandom(int x);
long rrandom(void);
int get_rand(int x, int y);
int rand_percent(int percentage);
int coin_toss(void);
/* ring.c */
void put_on_ring(void);
void do_put_on(object *ring, boolean on_left);
void remove_ring(void);
void un_put_on(object *ring);
void gr_ring(object *ring, boolean assign_wk);
void inv_rings(void);
void ring_stats(boolean pr);
/* room.c */
void light_up_room(int rn);
void light_passage(int row, int col);
void darken_room(short rn);
int get_dungeon_char(int row, int col);
int get_mask_char(unsigned short mask);
void gr_row_col(short *row, short *col, unsigned short mask);
int gr_room(void);
int party_objects(int rn);
int get_room_number(int row, int col);
int is_all_connected(void);
void visit_rooms(int rn);
void draw_magic_map(void);
void dr_course(object *monster, boolean entering, short row, short col);
int get_oth_room(short rn, short *row, short *col);
/* save.c */
char * expand_file_name(char *sfile, char *name_buffer);
void save_game(void);
void save_into_file(char *sfile);
void restore(char *fname);
void write_pack(object *pack, FILE *fp);
void read_pack(object *pack, FILE *fp, boolean is_rogue);
void rw_dungeon(FILE *fp, boolean rw);
void rw_id(struct id id_table[], FILE *fp, int n, boolean wr);
void write_string(char *s, FILE *fp);
void read_string(char *s, size_t capacity, FILE *fp);
void rw_rooms(FILE *fp, boolean rw);
void r_read(FILE *fp, char *buf, size_t n);
void r_write(FILE *fp, char *buf, size_t n);
boolean has_been_touched(struct rogue_time *saved_time, struct rogue_time *mod_time);
/* score.c */
void killed_by(object *monster, short other);
void win(void);
void quit(boolean from_intrpt);
void put_scores(object *monster, short other);
void insert_score(char scores[][82], char n_names[][30], char *n_name, short rank, short n, object *monster, int other);
int is_vowel(short ch);
void sell_pack(void);
int get_value(object *obj);
void id_all(void);
int name_cmp(char *s1, char *s2);
void xxxx(char *buf, short n);
long xxx(boolean st);
void nickize(char *buf, char *score, char *n_name);
void center(short row, char *buf);
void sf_error(void);
/* spec_hit.c */
void special_hit(object *monster);
void rust(object *monster);
void freeze(object *monster);
void steal_gold(object *monster);
void steal_item(object *monster);
void disappear(object *monster);
void cough_up(object *monster);
int try_to_cough(short row, short col, object *obj);
int seek_gold(object *monster);
int gold_at(short row, short col);
void check_gold_seeker(object *monster);
int check_imitator(object *monster);
int imitating(short row, short col);
void sting(object *monster);
void drop_level(void);
void drain_life(void);
int m_confuse(object *monster);
int flame_broil(object *monster);
void get_closer(short *row, short *col, short trow, short tcol);
/* throw.c */
void throw(void);
int throw_at_monster(object *monster, object *weapon);
object * get_thrown_at_monster(object *obj, short dir, short *row, short *col);
void flop_weapon(object *weapon, short row, short col);
void rand_around(short i, short *r, short *c);
/* trap.c */
int trap_at(int row, int col);
void trap_player(short row, short col);
void add_traps(void);
void id_trap(void);
void show_traps(void);
void search(short n, boolean is_auto);
/* use.c */
void quaff(void);
void read_scroll(void);
void vanish(object *obj, short rm, object *pack);
void potion_heal(int extra);
void idntfy(void);
void eat(void);
void hold_monster(void);
void tele(void);
void hallucinate(void);
void unhallucinate(void);
void unblind(void);
void relight(void);
void take_a_nap(void);
void go_blind(void);
char * get_ench_color(void);
void confuse(void);
void unconfuse(void);
void uncurse_all(void);
/* zap.c */
void zapp(void);
object * get_zapped_monster(short dir, short *row, short *col);
void zap_monster(object *monster, unsigned short kind);
void tele_away(object *monster);
void wizardize(void);

#ifdef CURSES
struct _win_st {
	short _cury, _curx;
	short _maxy, _maxx;
};

typedef struct _win_st WINDOW;

extern int LINES, COLS;
extern WINDOW *curscr;
extern char *CL;

char *md_gdtcf(void);
#else
#include <curses.h>
#ifdef CURSES
#undef CURSES
#endif /* CURSES */
#ifdef _WIN32
int rc2_win_refresh(WINDOW *win);
#ifndef RC2_WIN_INTERNAL
#undef refresh
#undef wrefresh
#define refresh() rc2_win_refresh(stdscr)
#define wrefresh(win) rc2_win_refresh(win)
#endif
#endif
#define rogue_mvinch(row, col) ((short)(mvinch((row), (col)) & A_CHARTEXT))
#endif /* CURSES */
