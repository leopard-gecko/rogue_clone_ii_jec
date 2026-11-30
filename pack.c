/*
 * pack.c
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

char *curse_message = "you can't, it appears to be cursed";

object *
add_to_pack(object *obj, object *pack, int condense)
{
	object *op;

	if (condense) {
		if ((op = check_duplicate(obj, pack))) {
			free_object(obj);
			return(op);
		} else {
			obj->ichar = next_avail_ichar();
		}
	}
	if (pack->next_object == 0) {
		pack->next_object = obj;
	} else {
		op = pack->next_object;

		while (op->next_object) {
			op = op->next_object;
		}
		op->next_object = obj;
	}
	obj->next_object = 0;
	return(obj);
}

void
take_from_pack(object *obj, object *pack)
{
	while (pack->next_object != obj) {
		pack = pack->next_object;
	}
	pack->next_object = pack->next_object->next_object;
}

object *
pick_up(int row, int col, short *status)
{
	object *obj;

	obj = object_at(&level_objects, row, col);
	*status = 1;
	if (!obj) {
		dungeon[row][col] &= (~OBJECT);
		*status = 0;
		return(0);
	}

	if ((obj->what_is == SCROL) && (obj->which_kind == SCARE_MONSTER) &&
		obj->picked_up) {
		message(JSTR("拾いあげたとたん、巻き物はちりになってしまった。", "the scroll turns to dust as you pick it up"), 0);
		dungeon[row][col] &= (~OBJECT);
		vanish(obj, 0, &level_objects);
		*status = 0;
		if (id_scrolls[SCARE_MONSTER].id_status == UNIDENTIFIED) {
			id_scrolls[SCARE_MONSTER].id_status = IDENTIFIED;
		}
		return(0);
	}
	if (obj->what_is == GOLD) {
		rogue.gold += obj->quantity;
		dungeon[row][col] &= ~(OBJECT);
		take_from_pack(obj, &level_objects);
		print_stats(STAT_GOLD);
		return(obj);	/* obj will be free_object()ed in one_move_rogue() */
	}
	if (pack_count(obj) >= MAX_PACK_COUNT) {
		message(JSTR("もうこれ以上、物は持てない。", "pack too full"), 1);
		return(0);
	}
	dungeon[row][col] &= ~(OBJECT);
	take_from_pack(obj, &level_objects);
	obj = add_to_pack(obj, &rogue.pack, 1);
	obj->picked_up = 1;
	return(obj);
}

void
drop(void)
{
	object *obj, *new;
	short ch;
	char desc[256];

	if (dungeon[rogue.row][rogue.col] & (OBJECT | STAIRS | TRAP)) {
		message(JSTR("そこには、すでに何かが置かれている。", "there's already something there"), 0);
		return;
	}
	if (!rogue.pack.next_object) {
		message(JSTR("落とす物を持っていない。", "you have nothing to drop"), 0);
		return;
	}
	if ((ch = pack_letter(JSTR("落とす物は？", "drop what?"), ALL_OBJECTS)) == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item."), 0);
		return;
	}
	if (obj->in_use_flags & BEING_WIELDED) {
		if (obj->is_cursed) {
			message(curse_message, 0);
			return;
		}
		unwield(rogue.weapon);
	} else if (obj->in_use_flags & BEING_WORN) {
		if (obj->is_cursed) {
			message(curse_message, 0);
			return;
		}
		mv_aquatars();
		unwear(rogue.armor);
		print_stats(STAT_ARMOR);
	} else if (obj->in_use_flags & ON_EITHER_HAND) {
		if (obj->is_cursed) {
			message(curse_message, 0);
			return;
		}
		un_put_on(obj);
	}
	obj->row = rogue.row;
	obj->col = rogue.col;

	if ((obj->quantity > 1) && (obj->what_is != WEAPON)) {
		obj->quantity--;
		new = alloc_object();
		*new = *obj;
		new->quantity = 1;
		obj = new;
	} else {
		obj->ichar = 'L';
		take_from_pack(obj, &rogue.pack);
	}
	place_at(obj, rogue.row, rogue.col);
	(void) strcpy(desc, JSTR("", "dropped "));
	get_desc(obj, desc+strlen(desc));
		if (rogue_lang_is_japanese) strcat(desc, "を落とした。");
	message(desc, 0);
	(void) reg_move();
}

object *
check_duplicate(object *obj, object *pack)
{
	object *op;

	if (!(obj->what_is & (WEAPON | FOOD | SCROL | POTION))) {
		return(0);
	}
	if ((obj->what_is == FOOD) && (obj->which_kind == FRUIT)) {
		return(0);
	}
	op = pack->next_object;

	while (op) {
		if ((op->what_is == obj->what_is) && 
			(op->which_kind == obj->which_kind)) {

			if ((obj->what_is != WEAPON) ||
			((obj->what_is == WEAPON) &&
			((obj->which_kind == ARROW) ||
			(obj->which_kind == DAGGER) ||
			(obj->which_kind == DART) ||
			(obj->which_kind == SHURIKEN)) &&
			(obj->quiver == op->quiver))) {
				op->quantity += obj->quantity;
				return(op);
			}
		}
		op = op->next_object;
	}
	return(0);
}

int
next_avail_ichar(void)
{
	register object *obj;
	register int i;
	boolean ichars[26];

	for (i = 0; i < 26; i++) {
		ichars[i] = 0;
	}
	obj = rogue.pack.next_object;
	while (obj) {
		ichars[(obj->ichar - 'a')] = 1;
		obj = obj->next_object;
	}
	for (i = 0; i < 26; i++) {
		if (!ichars[i]) {
			return(i + 'a');
		}
	}
	return('?');
}

void
wait_for_ack(void)
{
	while (rgetchar() != ' ') ;
}

int
pack_letter(char *prompt, unsigned short mask)
{
	short ch;
	unsigned short tmask = mask;

	if (!mask_pack(&rogue.pack, mask)) {
		message(JSTR("それは１つも持っていない。", "nothing appropriate"), 0);
		return(CANCEL);
	}
	for (;;) {

		message(prompt, 0);

		for (;;) {
			ch = rgetchar();
			if (!is_pack_letter(&ch, &mask)) {
				sound_bell();
			} else {
				break;
			}
		}

		if (ch == LIST) {
			check_message();
			inventory(&rogue.pack, mask);
		} else {
			break;
		}
		mask = tmask;
	}
	check_message();
	return(ch);
}

void
take_off(void)
{
	char desc[256];
	object *obj;

	if (rogue.armor) {
		if (rogue.armor->is_cursed) {
			message(curse_message, 0);
		} else {
			mv_aquatars();
			obj = rogue.armor;
			unwear(rogue.armor);
			(void) strcpy(desc, JSTR("", "was wearing "));
			get_desc(obj, desc+strlen(desc));
		if (rogue_lang_is_japanese) strcat(desc, "を脱いだ。");
			message(desc, 0);
			print_stats(STAT_ARMOR);
			(void) reg_move();
		}
	} else {
		message(JSTR("よろいを着ていない。", "not wearing any"), 0);
	}
}

void
wear(void)
{
	short ch;
	register object *obj;
	char desc[256];

	if (rogue.armor) {
		message(JSTR("他のよろいを着ている。", "your already wearing some"), 0);
		return;
	}
	ch = pack_letter(JSTR("どのよろいを？", "wear what?"), ARMOR);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item."), 0);
		return;
	}
	if (obj->what_is != ARMOR) {
		message(JSTR("それはよろいではない。", "you can't wear that"), 0);
		return;
	}
	obj->identified = 1;
	(void) strcpy(desc, JSTR("", "wearing "));
	get_desc(obj, desc+strlen(desc));
		if (rogue_lang_is_japanese) strcat(desc, "を身につけた。");
	message(desc, 0);
	do_wear(obj);
	print_stats(STAT_ARMOR);
	(void) reg_move();
}

void
unwear(object *obj)
{
	if (obj) {
		obj->in_use_flags &= (~BEING_WORN);
	}
	rogue.armor = (object *) 0;
}

void
do_wear(object *obj)
{
	rogue.armor = obj;
	obj->in_use_flags |= BEING_WORN;
	obj->identified = 1;
}

void
wield(void)
{
	short ch;
	register object *obj;
	char desc[256];

	if (rogue.weapon && rogue.weapon->is_cursed) {
		message(curse_message, 0);
		return;
	}
	ch = pack_letter(JSTR("どの武器を？", "wield what?"), WEAPON);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "No such item."), 0);
		return;
	}
	if (obj->what_is & (ARMOR | RING)) {
		sprintf(desc, JSTR("%sを武器にすることはできない。", "you can't wield %s"),
			((obj->what_is == ARMOR) ? JSTR("よろい", "armor") : JSTR("指輪", "rings")));
		message(desc, 0);
		return;
	}
	if (obj->in_use_flags & BEING_WIELDED) {
		message(JSTR("その武器はもう使っている。", "in use"), 0);
	} else {
		unwield(rogue.weapon);
		(void) strcpy(desc, JSTR("", "wielding "));
		get_desc(obj, desc+strlen(desc));
		if (rogue_lang_is_japanese) strcat(desc, "に持ちかえた。");
		message(desc, 0);
		do_wield(obj);
		(void) reg_move();
	}
}

void
do_wield(object *obj)
{
	rogue.weapon = obj;
	obj->in_use_flags |= BEING_WIELDED;
}

void
unwield(object *obj)
{
	if (obj) {
		obj->in_use_flags &= (~BEING_WIELDED);
	}
	rogue.weapon = (object *) 0;
}

void
call_it(void)
{
	short ch;
	register object *obj;
	struct id *id_table;
	char buf[MAX_TITLE_LENGTH+2];

	ch = pack_letter(JSTR("呼び名をつけるものは？", "call what?"), (SCROL | POTION | WAND | RING));

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item."), 0);
		return;
	}
	if (!(obj->what_is & (SCROL | POTION | WAND | RING))) {
		message(JSTR("それには呼び名をつけることができない。", "surely you already know what that's called"), 0);
		return;
	}
	id_table = get_id_table(obj);

	if (get_input_line(JSTR("呼び名は？", "call it:"),"",buf,MAX_TITLE_LENGTH,id_table[obj->which_kind].title,1,1)) {
		id_table[obj->which_kind].id_status = CALLED;
		(void) strcpy(id_table[obj->which_kind].title, buf);
	}
}

int
pack_count(object *new_obj)
{
	object *obj;
	short count = 0;

	obj = rogue.pack.next_object;

	while (obj) {
		if (obj->what_is != WEAPON) {
			count += obj->quantity;
		} else if (!new_obj) {
			count++;
		} else if ((new_obj->what_is != WEAPON) ||
			((obj->which_kind != ARROW) &&
			(obj->which_kind != DAGGER) &&
			(obj->which_kind != DART) &&
			(obj->which_kind != SHURIKEN)) ||
			(new_obj->which_kind != obj->which_kind) ||
			(obj->quiver != new_obj->quiver)) {
			count++;
		}
		obj = obj->next_object;
	}
	return(count);
}

boolean
mask_pack(object *pack, unsigned short mask)
{
	while (pack->next_object) {
		pack = pack->next_object;
		if (pack->what_is & mask) {
			return(1);
		}
	}
	return(0);
}

int
is_pack_letter(short *c, unsigned short *mask)
{
	if (((*c == '?') || (*c == '!') || (*c == ':') || (*c == '=') ||
		(*c == ')') || (*c == ']') || (*c == '/') || (*c == ','))) {
		switch(*c) {
		case '?':
			*mask = SCROL;
			break;
		case '!':
			*mask = POTION;
			break;
		case ':':
			*mask = FOOD;
			break;
		case ')':
			*mask = WEAPON;
			break;
		case ']':
			*mask = ARMOR;
			break;
		case '/':
			*mask = WAND;
			break;
		case '=':
			*mask = RING;
			break;
		case ',':
			*mask = AMULET;
			break;
		}
		*c = LIST;
		return(1);
	}
	return(((*c >= 'a') && (*c <= 'z')) || (*c == CANCEL) || (*c == LIST));
}

int
has_amulet(void)
{
	return(mask_pack(&rogue.pack, AMULET));
}

void
kick_into_pack(void)
{
	object *obj;
	char desc[256];
	short n, stat;

	if (!(dungeon[rogue.row][rogue.col] & OBJECT)) {
		message(JSTR("ここには、何もない。", "nothing here"), 0);
	} else {
		if ((obj = pick_up(rogue.row, rogue.col, &stat))) {
			get_desc(obj, desc);
			if (obj->what_is == GOLD) {
				if (rogue_lang_is_japanese) strcat(desc, "を見つけた。");
				message(desc, 0);
				free_object(obj);
			} else {
				n = strlen(desc);
				desc[n] = '(';
				desc[n+1] = obj->ichar;
				desc[n+2] = ')';
				desc[n+3] = 0;
				if (rogue_lang_is_japanese) strcat(desc, "を手に入れた。");
				message(desc, 0);
			}
		}
		if (obj || (!stat)) {
			(void) reg_move();
		}
	}
}
