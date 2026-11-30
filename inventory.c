/*
 * inventory.c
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

#define swap_string(x,y) {t = x; x = y; y = t;}

boolean is_wood[WANDS];

char *wand_materials[WAND_MATERIALS] = {
	"steel ",
	"bronze ",
	"gold ",
	"silver ",
	"copper ",
	"nickel ",
	"cobalt ",
	"tin ",
	"iron ",
	"magnesium ",
	"chrome ",
	"carbon ",
	"platinum ",
	"silicon ",
	"titanium ",

	"teak ",
	"oak ",
	"cherry ",
	"birch ",
	"pine ",
	"cedar ",
	"redwood ",
	"balsa ",
	"ivory ",
	"walnut ",
	"maple ",
	"mahogany ",
	"elm ",
	"palm ",
	"wooden "
};

char *gems[GEMS] = {
	"diamond ",
	"stibotantalite ",
	"lapis-lazuli ",
	"ruby ",
	"emerald ",
	"sapphire ",
	"amethyst ",
	"quartz ",
	"tiger-eye ",
	"opal ",
	"agate ",
	"turquoise ",
	"pearl ",
	"garnet "
};

char *syllables[MAXSYLLABLES] = {
	"blech ",
	"foo ",
	"barf ",
	"rech ",
	"bar ",
	"blech ",
	"quo ",
	"bloto ",
	"woh ",
	"caca ",
	"blorp ",
	"erp ",
	"festr ",
	"rot ",
	"slie ",
	"snorf ",
	"iky ",
	"yuky ",
	"ooze ",
	"ah ",
	"bahl ",
	"zep ",
	"druhl ",
	"flem ",
	"behil ",
	"arek ",
	"mep ",
	"zihr ",
	"grit ",
	"kona ",
	"kini ",
	"ichi ",
	"niah ",
	"ogr ",
	"ooh ",
	"ighr ",
	"coph ",
	"swerr ",
	"mihln ",
	"poxi "
};

extern boolean wizard;

void
inventory(object *pack, unsigned short mask)
{
    object *obj;
    int i = 0, row, col, width, maxlen = 27, first, count;
    char descs[MAX_PACK_COUNT][256];
    WINDOW *saved;

    if (!pack->next_object) {
        message(JSTR("持ちものは、１つも持っていない。", "your pack is empty"), 0);
        return;
    }
    for (obj = pack->next_object; obj && i < MAX_PACK_COUNT; obj = obj->next_object) {
        if (!(obj->what_is & mask)) continue;
        descs[i][0] = ' ';
        descs[i][1] = obj->ichar;
        descs[i][2] = ((obj->what_is & ARMOR) && obj->is_protected) ? '}' : ')';
        descs[i][3] = ' ';
        get_desc(obj, descs[i] + 4);
        descs[i][utf8_prefix(descs[i], strlen(descs[i]), DCOLS - 2)] = 0;
        width = utf8_display_width(descs[i]);
        if (width > maxlen) maxlen = width;
        ++i;
    }
    col = DCOLS - maxlen - 2;
    saved = dupwin(stdscr);
    if (!saved) { message(JSTR("持ちものを表示できません。", "cannot display inventory"), 0); return; }
    /* Keep the original right-aligned overlay, but use screen cells and
     * save the window itself (not one-byte copies of wide characters). */
    first = 0;
    do {
        count = i - first;
        if (count > DROWS - 2) count = DROWS - 2;
        for (row = 0; row < count; ++row) {
            move(row, col); clrtoeol();
            utf8_draw(row, col, descs[first + row], DCOLS - 1 - col);
        }
        move(count, col); clrtoeol();
        utf8_draw(count, col, JSTR(" --スペースで続く-- ", " --press space to continue--"), DCOLS - 1 - col);
        refresh();
        wait_for_ack();
        copywin(saved, stdscr, 0, 0, 0, 0, DROWS - 1, DCOLS - 1, 0);
        first += count;
    } while (first < i);
    delwin(saved);
    move(0, 0); clrtoeol();
    move(rogue.row, rogue.col);
    refresh();
}

void
mix_colors(void)
{
	short i, j, k;
	char *t;

	for (i = 0; i <= 32; i++) {
		j = get_rand(0, (POTIONS - 1));
		k = get_rand(0, (POTIONS - 1));
		swap_string(id_potions[j].title, id_potions[k].title);
	}
}

void
make_scroll_titles(void)
{
	short i, j, n;
	short sylls, s;

	for (i = 0; i < SCROLS; i++) {
		sylls = get_rand(2, 5);
		(void) strcpy(id_scrolls[i].title, "'");

		for (j = 0; j < sylls; j++) {
			s = get_rand(1, (MAXSYLLABLES-1));
			(void) strcat(id_scrolls[i].title, syllables[s]);
		}
		n = strlen(id_scrolls[i].title);
		(void) strcpy(id_scrolls[i].title+(n-1), "' ");
	}
}

/* Translate a generated title from its saved English syllables. */
static void scroll_title_ja(char *out, size_t cap, const char *title)
{
    static const char *ja[MAXSYLLABLES] = {
        "ぶれく", "ふぅ", "ばーふ", "れく", "ばぁ", "ぶれく", "くお", "ぶろと",
        "うぉ", "かか", "ぶろるぷ", "えるぷ", "ふぇすとる", "ろと", "すりぃ", "すのるふ",
        "いきぃ", "ゆきぃ", "うぅず", "あぁ", "ばぁる", "ぜぷ", "どるぅる", "ふれむ",
        "べひる", "あれく", "めぷ", "じぃあ", "ぐりと", "こな", "きに", "いち",
        "にあ", "おぐる", "うぅ", "いぐる", "こふ", "すうぇる", "みるん", "ぽきし"
    };
    size_t used = 0, n, k;
    const char *p = title;
    out[0] = 0;
    if (*p++ != '\'') { snprintf(out, cap, "%s", title); return; }
    while (*p && *p != '\'') {
        n = strcspn(p, " '");
        if (!n) { ++p; continue; }
        for (k = 0; k < MAXSYLLABLES; ++k)
            if (strlen(syllables[k]) == n+1 && !memcmp(p, syllables[k], n)) break;
        if (k == MAXSYLLABLES) { snprintf(out, cap, "%s", title); return; }
        /* Keep one ASCII space between syllables, as in Clone III. */
        if (used + (used != 0) + strlen(ja[k]) >= cap) break;
        if (used != 0) out[used++] = ' ';
        memcpy(out+used, ja[k], strlen(ja[k])+1);
        used += strlen(ja[k]);
        p += n;
    }
}

static void get_desc_ja(object *obj, char *desc)
{
    struct id *id;
    char core[160], title[128], bonus[32] = "", count[24] = "";
    const char *name = name_of(obj), *suffix = "";
    int known;
    if (obj->what_is == AMULET) { strcpy(desc, "イェンダーの魔除け"); return; }
    if (obj->what_is == GOLD) { sprintf(desc, "%d個の金塊", obj->quantity); return; }
    if (obj->quantity > 1 && obj->what_is != ARMOR) {
        const char *counter = "個の";
        if (obj->what_is == SCROL || (obj->what_is == WEAPON &&
            (obj->which_kind == DART || obj->which_kind == ARROW || obj->which_kind == DAGGER))) counter = "本の";
        if (obj->what_is == WEAPON && obj->which_kind == SHURIKEN) counter = "枚の";
        snprintf(count, sizeof count, "%d%s", obj->quantity, counter);
    }
    if (obj->what_is == FOOD) {
        if (obj->which_kind == RATION) {
            count[0] = 0;
            snprintf(core, sizeof core, "%d袋の食糧", obj->quantity);
        } else snprintf(core, sizeof core, "%s", name);
    } else {
        id = &get_id_table(obj)[obj->which_kind];
        known = wizard || id->id_status == IDENTIFIED ||
            ((obj->what_is & (WEAPON|ARMOR|WAND|RING)) && obj->identified);
        if (obj->what_is == ARMOR) {
            if (obj->identified || wizard)
                snprintf(core, sizeof core, "(%+d) %s[守備 %d]", obj->d_enchant, rogue_local_name(id->title), get_armor_class(obj));
            else snprintf(core, sizeof core, "%s", rogue_local_name(id->title));
        } else if (obj->what_is == WEAPON) {
            if (obj->identified || wizard) snprintf(bonus, sizeof bonus, "(%+d,%+d) ", obj->hit_enchant, obj->d_enchant);
            snprintf(core, sizeof core, "%s%s%s", bonus, count, name);
            count[0] = 0;
        } else if (known) {
            if (obj->what_is == WAND && (wizard || obj->identified)) snprintf(bonus, sizeof bonus, "[%d]", obj->class);
            if (obj->what_is == RING && (wizard || obj->identified) && (obj->which_kind == DEXTERITY || obj->which_kind == ADD_STRENGTH))
                snprintf(bonus, sizeof bonus, "%s%d ", obj->class > 0 ? "+" : "", obj->class);
            if (obj->what_is == RING) snprintf(core, sizeof core, "%s%s%s", bonus, rogue_local_name(id->real), name);
            else snprintf(core, sizeof core, "%s%s%s", rogue_local_name(id->real), name, bonus);
        } else if (id->id_status == CALLED) {
            snprintf(core, sizeof core, "%s「%s」と呼ぶ", name, id->title);
        } else if (obj->what_is == SCROL) {
            scroll_title_ja(title, sizeof title, id->title);
            snprintf(core, sizeof core, "「%s」と書かれた巻き物", title);
        } else {
            snprintf(core, sizeof core, "%s%s%s", rogue_local_name(id->title), obj->what_is == POTION ? "" : "の", name);
        }
    }
    if (obj->in_use_flags & BEING_WIELDED) suffix = "（使っている）";
    else if (obj->in_use_flags & BEING_WORN) suffix = "（着ている）";
    else if (obj->in_use_flags & ON_LEFT_HAND) suffix = "（左手）";
    else if (obj->in_use_flags & ON_RIGHT_HAND) suffix = "（右手）";
    sprintf(desc, "%s%s%s", count, core, suffix);
}

void
get_desc(object *obj, char *desc)
{
	char *item_name;
	struct id *id_table;
	char more_info[32];
	short i;

	if (rogue_lang_is_japanese) { get_desc_ja(obj, desc); return; }
	if (obj->what_is == AMULET) {
		(void) strcpy(desc, "the amulet of Yendor ");
		return;
	}
	item_name = name_of(obj);

	if (obj->what_is == GOLD) {
		sprintf(desc, "%d pieces of gold", obj->quantity);
		return;
	}

	if (obj->what_is != ARMOR) {
		if (obj->quantity == 1) {
			(void) strcpy(desc, "a ");
		} else {
			sprintf(desc, "%d ", obj->quantity);
		}
	}
	if (obj->what_is == FOOD) {
		if (obj->which_kind == RATION) {
			if (obj->quantity > 1) {
				sprintf(desc, "%d rations of ", obj->quantity);
			} else {
				(void) strcpy(desc, "some ");
			}
		} else {
			(void) strcpy(desc, "a ");
		}
		(void) strcat(desc, item_name);
		goto ANA;
	}
	id_table = get_id_table(obj);

	if (wizard) {
		goto ID;
	}
	if (obj->what_is & (WEAPON | ARMOR | WAND | RING)) {
		goto CHECK;
	}

	switch(id_table[obj->which_kind].id_status) {
	case UNIDENTIFIED:
CHECK:
		switch(obj->what_is) {
		case SCROL:
			(void) strcat(desc, item_name);
			(void) strcat(desc, "entitled: ");
			(void) strcat(desc, id_table[obj->which_kind].title);
			break;
		case POTION:
			(void) strcat(desc, id_table[obj->which_kind].title);
			(void) strcat(desc, item_name);
			break;
		case WAND:
		case RING:
			if (obj->identified ||
			(id_table[obj->which_kind].id_status == IDENTIFIED)) {
				goto ID;
			}
			if (id_table[obj->which_kind].id_status == CALLED) {
				goto CALL;
			}
			(void) strcat(desc, id_table[obj->which_kind].title);
			(void) strcat(desc, item_name);
			break;
		case ARMOR:
			if (obj->identified) {
				goto ID;
			}
			(void) strcpy(desc, id_table[obj->which_kind].title);
			break;
		case WEAPON:
			if (obj->identified) {
				goto ID;
			}
			(void) strcat(desc, name_of(obj));
			break;
		}
		break;
	case CALLED:
CALL:	switch(obj->what_is) {
		case SCROL:
		case POTION:
		case WAND:
		case RING:
			(void) strcat(desc, item_name);
			(void) strcat(desc, "called ");
			(void) strcat(desc, id_table[obj->which_kind].title);
			break;
		}
		break;
	case IDENTIFIED:
ID:		switch(obj->what_is) {
		case SCROL:
		case POTION:
			(void) strcat(desc, item_name);
			(void) strcat(desc, id_table[obj->which_kind].real);
			break;
		case RING:
			if (wizard || obj->identified) {
				if ((obj->which_kind == DEXTERITY) ||
					(obj->which_kind == ADD_STRENGTH)) {
					sprintf(more_info, "%s%d ", ((obj->class > 0) ? "+" : ""),
						obj->class);
					(void) strcat(desc, more_info);
				}
			}
			(void) strcat(desc, item_name);
			(void) strcat(desc, id_table[obj->which_kind].real);
			break;
		case WAND:
			(void) strcat(desc, item_name);
			(void) strcat(desc, id_table[obj->which_kind].real);
			if (wizard || obj->identified) {
				sprintf(more_info, "[%d]", obj->class);
				(void) strcat(desc, more_info);
			}
			break;
		case ARMOR:
			sprintf(desc, "%s%d ", ((obj->d_enchant >= 0) ? "+" : ""),
			obj->d_enchant);
			(void) strcat(desc, id_table[obj->which_kind].title);
			sprintf(more_info, "[%d] ", get_armor_class(obj));
			(void) strcat(desc, more_info);
			break;
		case WEAPON:
			sprintf(desc+strlen(desc), "%s%d,%s%d ",
			((obj->hit_enchant >= 0) ? "+" : ""),
			obj->hit_enchant,
			((obj->d_enchant >= 0) ? "+" : ""),
			obj->d_enchant);
			(void) strcat(desc, name_of(obj));
			break;
		}
		break;
	}
ANA:
	if (!strncmp(desc, "a ", 2)) {
		if (is_vowel(desc[2])) {
			for (i = strlen(desc) + 1; i > 1; i--) {
				desc[i] = desc[i-1];
			}
			desc[1] = 'n';
		}
	}
	if (obj->in_use_flags & BEING_WIELDED) {
		(void) strcat(desc, "in hand");
	} else if (obj->in_use_flags & BEING_WORN) {
		(void) strcat(desc, "being worn");
	} else if (obj->in_use_flags & ON_LEFT_HAND) {
		(void) strcat(desc, "on left hand");
	} else if (obj->in_use_flags & ON_RIGHT_HAND) {
		(void) strcat(desc, "on right hand");
	}
}

void
get_wand_and_ring_materials(void)
{
	short i, j;
	boolean used[WAND_MATERIALS];

	for (i = 0; i < WAND_MATERIALS; i++) {
		used[i] = 0;
	}
	for (i = 0; i < WANDS; i++) {
		do {
			j = get_rand(0, WAND_MATERIALS-1);
		} while (used[j]);
		used[j] = 1;
		(void) strcpy(id_wands[i].title, wand_materials[j]);
		is_wood[i] = (j > MAX_METAL);
	}
	for (i = 0; i < GEMS; i++) {
		used[i] = 0;
	}
	for (i = 0; i < RINGS; i++) {
		do {
			j = get_rand(0, GEMS-1);
		} while (used[j]);
		used[j] = 1;
		(void) strcpy(id_rings[i].title, gems[j]);
	}
}

void
single_inv(short ichar)
{
	short ch;
	char desc[256];
	object *obj;

	ch = ichar ? ichar : pack_letter(JSTR("調べる持ちものの種類は？", "inventory what?"), ALL_OBJECTS);

	if (ch == CANCEL) {
		return;
	}
	if (!(obj = get_letter_object(ch))) {
		message(JSTR("それは持っていない。", "no such item."), 0);
		return;
	}
	desc[0] = ch;
	desc[1] = ((obj->what_is & ARMOR) && obj->is_protected) ? '}' : ')';
	desc[2] = ' ';
	desc[3] = 0;
	get_desc(obj, desc+3);
	message(desc, 0);
}

struct id *
get_id_table(object *obj)
{
	switch(obj->what_is) {
	case SCROL:
		return(id_scrolls);
	case POTION:
		return(id_potions);
	case WAND:
		return(id_wands);
	case RING:
		return(id_rings);
	case WEAPON:
		return(id_weapons);
	case ARMOR:
		return(id_armors);
	}
	return((struct id *) 0);
}

void
inv_armor_weapon(boolean is_weapon)
{
	if (is_weapon) {
		if (rogue.weapon) {
			single_inv(rogue.weapon->ichar);
		} else {
			message(JSTR("武器は使っていない。", "not wielding anything"), 0);
		}
	} else {
		if (rogue.armor) {
			single_inv(rogue.armor->ichar);
		} else {
			message(JSTR("よろいは着ていない。", "not wearing anything"), 0);
		}
	}
}
