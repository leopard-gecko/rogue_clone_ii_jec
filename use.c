/*
 * use.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

#include "rogue.h"

short halluc = 0;
short blind = 0;
short confused = 0;
short levitate = 0;
short haste_self = 0;
boolean see_invisible = 0;
short extra_hp = 0;
boolean detect_monster = 0;
char *strange_feeling = "you have a strange feeling for a moment, then it passes";

extern short bear_trap;
extern char hunger_str[];
extern short cur_room;
extern long level_points[];
extern boolean being_held;
extern char *fruit, *you_can_move_again;
extern boolean sustain_strength;

void
quaff(void)
{
	short ch;
	char buf[256];
	object *obj;

	ch = pack_letter(JSTR("飲む水薬は？", "quaff what?"), POTION);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item."), 0);
		return;
	}
	if (obj->what_is != POTION) {
		message(JSTR("それは飲めない。", "you can't drink that"), 0);
		return;
	}
	switch(obj->which_kind) {
		case INCREASE_STRENGTH:
			message(JSTR("強くなった気がするぞ。このはちきれそうな筋肉！", "you feel stronger now, what bulging muscles!"),
			0);
			rogue.str_current++;
			if (rogue.str_current > rogue.str_max) {
				rogue.str_max = rogue.str_current;
			}
			break;
		case RESTORE_STRENGTH:
			rogue.str_current = rogue.str_max;
			message(JSTR("これはうまい。身体中があたたまる。", "this tastes great, you feel warm all over"), 0);
			break;
		case HEALING:
			message(JSTR("気分がよくなってきた。", "you begin to feel better"), 0);
			potion_heal(0);
			break;
		case EXTRA_HEALING:
			message(JSTR("とても気分がよくなってきた。", "you begin to feel much better"), 0);
			potion_heal(1);
			break;
		case POISON:
			if (!sustain_strength) {
				rogue.str_current -= get_rand(1, 3);
				if (rogue.str_current < 1) {
					rogue.str_current = 1;
				}
			}
			message(JSTR("すごく具合が悪くなった。", "you feel very sick now"), 0);
			if (halluc) {
				unhallucinate();
			}
			break;
		case RAISE_LEVEL:
			rogue.exp_points = level_points[rogue.exp - 1];
			add_exp(1, 1);
			break;
		case BLINDNESS:
			go_blind();
			break;
		case HALLUCINATION:
			message(JSTR("わお！ 何もかもが宇宙っぽく見える！", "oh wow, everything seems so cosmic"), 0);
			halluc += get_rand(500, 800);
			break;
		case DETECT_MONSTER:
			show_monsters();
			if (!(level_monsters.next_monster)) {
				message(strange_feeling, 0);
			}
			break;
		case DETECT_OBJECTS:
			if (level_objects.next_object) {
				if (!blind) {
					show_objects();
				}
			} else {
				message(strange_feeling, 0);
			}
			break;
		case CONFUSION:
			message((halluc ? JSTR("トリップしている気分だ！", "what a trippy feeling") :
			JSTR("ちょっと待った、何が起こったんだ？え？なに？だれ？", "you feel confused")), 0);
			confuse();
			break;
		case LEVITATION:
			message(JSTR("体が宙に浮き始めた。", "you start to float in the air"), 0);
			levitate += get_rand(15, 30);
			being_held = bear_trap = 0;
			break;
		case HASTE_SELF:
			message(JSTR("動きが素早くなったようだ。", "you feel yourself moving much faster"), 0);
			haste_self += get_rand(11, 21);
			if (!(haste_self % 2)) {
				haste_self++;
			}
			break;
		case SEE_INVISIBLE:
			if (rogue_lang_is_japanese)
                snprintf(buf, sizeof(buf), "う〜む、%.*sジュースのような味がする。",
                    (int)(strlen(fruit) - (strlen(fruit) && fruit[strlen(fruit)-1] == ' ')), fruit);
            else
                sprintf(buf, "hmm, this potion tastes like %sjuice", fruit);
			message(buf, 0);
			if (blind) {
				unblind();
			}
			see_invisible = 1;
			relight();
			break;
	}
	print_stats((STAT_STRENGTH | STAT_HP));
	if (id_potions[obj->which_kind].id_status != CALLED) {
		id_potions[obj->which_kind].id_status = IDENTIFIED;
	}
	vanish(obj, 1, &rogue.pack);
}

void
read_scroll(void)
{
	short ch;
	object *obj;
	char msg[256];

	ch = pack_letter(JSTR("読む巻き物は？", "read what?"), SCROL);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item."), 0);
		return;
	}
	if (obj->what_is != SCROL) {
		message(JSTR("それは読めない。", "you can't read that"), 0);
		return;
	}
	switch(obj->which_kind) {
		case SCARE_MONSTER:
			message(JSTR("遠くから、狂ったような笑い声が聞こえてくる。", "you hear a maniacal laughter in the distance"),
			0);
			break;
		case HOLD_MONSTER:
			hold_monster();
			break;
		case ENCH_WEAPON:
			if (rogue.weapon) {
				if (rogue.weapon->what_is == WEAPON) {
					if (rogue_lang_is_japanese)
                        snprintf(msg, sizeof msg, "手に持った%sが、少しのあいだ%s輝きに包まれた。", name_of(rogue.weapon), get_ench_color());
                    else sprintf(msg, "your %sglow%s %sfor a moment",
					name_of(rogue.weapon),
					((rogue.weapon->quantity <= 1) ? "s" : ""),
					get_ench_color());
					message(msg, 0);
					if (coin_toss()) {
						rogue.weapon->hit_enchant++;
					} else {
						rogue.weapon->d_enchant++;
					}
				}
				rogue.weapon->is_cursed = 0;
			} else {
				message(JSTR("手がぴりぴりする。", "your hands tingle"), 0);
			}
			break;
		case ENCH_ARMOR:
			if (rogue.armor) {
				sprintf(msg, JSTR("着ているよろいが、少しのあいだ%s輝きに包まれた。", "your armor glows %sfor a moment"),
				get_ench_color());
				message(msg, 0);
				rogue.armor->d_enchant++;
				rogue.armor->is_cursed = 0;
				print_stats(STAT_ARMOR);
			} else {
				message(JSTR("身の毛がよだった。", "your skin crawls"), 0);
			}
			break;
		case IDENTIFY:
			message(JSTR("これは持ちものを調べる巻き物だった。", "this is a scroll of identify"), 0);
			obj->identified = 1;
			id_scrolls[obj->which_kind].id_status = IDENTIFIED;
			idntfy();
			break;
		case TELEPORT:
			tele();
			break;
		case SLEEP:
			message(JSTR("知らないうちに眠り込んでしまった。", "you fall asleep"), 0);
			take_a_nap();
			break;
		case PROTECT_ARMOR:
			if (rogue.armor) {
				message( JSTR("着ているよろいは、輝く金色のシールドに包まれた。", "your armor is covered by a shimmering gold shield"),0);
				rogue.armor->is_protected = 1;
				rogue.armor->is_cursed = 0;
			} else {
				message(JSTR("ニキビが消えたようだ。", "your acne seems to have disappeared"), 0);
			}
			break;
		case REMOVE_CURSE:
				message((!halluc) ?
					JSTR("誰かに見守られているような気がした。", "you feel as though someone is watching over you") :
					JSTR("宇宙の一体性に触れた気がした。", "you feel in touch with the universal oneness"), 0);
			uncurse_all();
			break;
		case CREATE_MONSTER:
			create_monster();
			break;
		case AGGRAVATE_MONSTER:
			aggravate();
			break;
		case MAGIC_MAPPING:
			message(JSTR("この巻き物には地図が描かれているようだ。", "this scroll seems to have a map on it"), 0);
			draw_magic_map();
			break;
	}
	if (id_scrolls[obj->which_kind].id_status != CALLED) {
		id_scrolls[obj->which_kind].id_status = IDENTIFIED;
	}
	vanish(obj, (obj->which_kind != SLEEP), &rogue.pack);
}

/* vanish() does NOT handle a quiver of weapons with more than one
   arrow (or whatever) in the quiver.  It will only decrement the count.
*/

void
vanish(object *obj, short rm, object *pack)
{
	if (obj->quantity > 1) {
		obj->quantity--;
	} else {
		if (obj->in_use_flags & BEING_WIELDED) {
			unwield(obj);
		} else if (obj->in_use_flags & BEING_WORN) {
			unwear(obj);
		} else if (obj->in_use_flags & ON_EITHER_HAND) {
			un_put_on(obj);
		}
		take_from_pack(obj, pack);
		free_object(obj);
	}
	if (rm) {
		(void) reg_move();
	}
}

void
potion_heal(int extra)
{
	float ratio;
	short add;

	rogue.hp_current += rogue.exp;

	ratio = ((float)rogue.hp_current) / rogue.hp_max;

	if (ratio >= 1.00) {
		rogue.hp_max += (extra ? 2 : 1);
		extra_hp += (extra ? 2 : 1);
		rogue.hp_current = rogue.hp_max;
	} else if (ratio >= 0.90) {
		rogue.hp_max += (extra ? 1 : 0);
		extra_hp += (extra ? 1 : 0);
		rogue.hp_current = rogue.hp_max;
	} else {
		if (ratio < 0.33) {
			ratio = 0.33;
		}
		if (extra) {
			ratio += ratio;
		}
		add = (short)(ratio * ((float)rogue.hp_max - rogue.hp_current));
		rogue.hp_current += add;
		if (rogue.hp_current > rogue.hp_max) {
			rogue.hp_current = rogue.hp_max;
		}
	}
	if (blind) {
		unblind();
	}
	if (confused && extra) {
			unconfuse();
	} else if (confused) {
		confused = (confused / 2) + 1;
	}
	if (halluc && extra) {
		unhallucinate();
	} else if (halluc) {
		halluc = (halluc / 2) + 1;
	}
}

void
idntfy(void)
{
	short ch;
	object *obj;
	struct id *id_table;
	char desc[256];
AGAIN:
	ch = pack_letter(JSTR("調べる持ちものは？", "what would you like to identify?"), ALL_OBJECTS);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item, try again"), 0);
		message("", 0);
		check_message();
		goto AGAIN;
	}
	obj->identified = 1;
	if (obj->what_is & (SCROL | POTION | WEAPON | ARMOR | WAND | RING)) {
		id_table = get_id_table(obj);
		id_table[obj->which_kind].id_status = IDENTIFIED;
	}
	get_desc(obj, desc);
	message(desc, 0);
}

void
eat(void)
{
	short ch;
	short moves;
	object *obj;
	char buf[256];

	ch = pack_letter(JSTR("食べる物は？", "eat what?"), FOOD);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item."), 0);
		return;
	}
	if (obj->what_is != FOOD) {
		message(JSTR("それは食べられない。", "you can't eat that"), 0);
		return;
	}
	if ((obj->which_kind == FRUIT) || rand_percent(60)) {
		moves = get_rand(900, 1100);
		if (obj->which_kind == RATION) {
			message(JSTR("ああ、おいしかった。", "yum, that tasted good"), 0);
		} else {
			if (rogue_lang_is_japanese)
                snprintf(buf, sizeof(buf), "ああ、美味しい%.*sだった。",
                    (int)(strlen(fruit) - (strlen(fruit) && fruit[strlen(fruit)-1] == ' ')), fruit);
            else
                sprintf(buf, "my, that was a yummy %s", fruit);
			message(buf, 0);
		}
	} else {
		moves = get_rand(700, 900);
		message(JSTR("げげっ、ひどい味だ。", "yuk, that food tasted awful"), 0);
		add_exp(2, 1);
	}
	rogue.moves_left /= 3;
	rogue.moves_left += moves;
	hunger_str[0] = 0;
	print_stats(STAT_HUNGER);

	vanish(obj, 1, &rogue.pack);
}

void
hold_monster(void)
{
	short i, j;
	short mcount = 0;
	object *monster;
	short row, col;

	for (i = -2; i <= 2; i++) {
		for (j = -2; j <= 2; j++) {
			row = rogue.row + i;
			col = rogue.col + j;
			if ((row < MIN_ROW) || (row > (DROWS-2)) || (col < 0) ||
				 (col > (DCOLS-1))) {
				continue;
			}
			if (dungeon[row][col] & MONSTER) {
				monster = object_at(&level_monsters, row, col);
				if (!monster) {
					dungeon[row][col] &= (~MONSTER);
					continue;
				}
				monster->m_flags |= ASLEEP;
				monster->m_flags &= (~WAKENS);
				mcount++;
			}
		}
	}
	if (mcount == 0) {
		message(JSTR("急に、体から力が抜けていくような気がした。", "you feel a strange sense of loss"), 0);
	} else if (mcount == 1) {
		message(JSTR("怪物は動けなくなった。", "the monster freezes"), 0);
	} else {
		message(JSTR("怪物どもは動けなくなった。", "the monsters around you freeze"), 0);
	}
}

void
tele(void)
{
	mvaddch(rogue.row, rogue.col, get_dungeon_char(rogue.row, rogue.col));

	if (cur_room >= 0) {
		darken_room(cur_room);
	}
	put_player(get_room_number(rogue.row, rogue.col));
	being_held = 0;
	bear_trap = 0;
}

void
hallucinate(void)
{
	object *obj, *monster;
	short ch;

	if (blind) return;

	obj = level_objects.next_object;

	while (obj) {
		ch = rogue_mvinch(obj->row, obj->col);
		if (((ch < 'A') || (ch > 'Z')) &&
			((obj->row != rogue.row) || (obj->col != rogue.col)))
		if ((ch != ' ') && (ch != '.') && (ch != '#') && (ch != '+')) {
			addch(gr_obj_char());
		}
		obj = obj->next_object;
	}
	monster = level_monsters.next_monster;

	while (monster) {
		ch = rogue_mvinch(monster->row, monster->col);
		if ((ch >= 'A') && (ch <= 'Z')) {
			addch(get_rand('A', 'Z'));
		}
		monster = monster->next_monster;
	}
}

void
unhallucinate(void)
{
	halluc = 0;
	relight();
	message(JSTR("すべてがとてもつまらなく見える。", "everything looks SO boring now"), 1);
}

void
unblind(void)
{
	blind = 0;
	message(JSTR("暗闇のとばりが上がってゆく。", "the veil of darkness lifts"), 1);
	relight();
	if (halluc) {
		hallucinate();
	}
	if (detect_monster) {
		show_monsters();
	}
}

void
relight(void)
{
	if (cur_room == PASSAGE) {
		light_passage(rogue.row, rogue.col);
	} else {
		light_up_room(cur_room);
	}
	mvaddch(rogue.row, rogue.col, rogue.fchar);
}

void
take_a_nap(void)
{
	short i;

	i = get_rand(2, 5);
	md_sleep(1);

	while (i--) {
		mv_mons();
	}
	md_sleep(1);
	message(you_can_move_again, 0);
}

void
go_blind(void)
{
	short i, j;

	if (!blind) {
		message(JSTR("深い暗闇のとばりがあたりをおおってゆく。", "a cloak of darkness falls around you"), 0);
	}
	blind += get_rand(500, 800);

	if (detect_monster) {
		object *monster;

		monster = level_monsters.next_monster;

		while (monster) {
			mvaddch(monster->row, monster->col, monster->trail_char);
			monster = monster->next_monster;
		}
	}
	if (cur_room >= 0) {
		for (i = rooms[cur_room].top_row + 1;
			 i < rooms[cur_room].bottom_row; i++) {
			for (j = rooms[cur_room].left_col + 1;
				 j < rooms[cur_room].right_col; j++) {
				mvaddch(i, j, ' ');
			}
		}
	}
	mvaddch(rogue.row, rogue.col, rogue.fchar);
}

char *
get_ench_color(void)
{
	if (halluc) {
		return(rogue_local_name(id_potions[get_rand(0, POTIONS-1)].title));
	}
	return(JSTR("青い", "blue "));
}

void
confuse(void)
{
	confused += get_rand(12, 22);
}

void
unconfuse(void)
{
	char msg[256];

	confused = 0;
	sprintf(msg, JSTR("ようやく、%sおさまってきた。", "you feel less %s now"), (halluc ? JSTR("トリップ感覚が", "trippy") : JSTR("混乱が", "confused")));
	message(msg, 1);
}

void
uncurse_all(void)
{
	object *obj;

	obj = rogue.pack.next_object;

	while (obj) {
		obj->is_cursed = 0;
		obj = obj->next_object;
	}
}
