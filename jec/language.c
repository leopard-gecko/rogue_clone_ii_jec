/* Runtime language selection for Rogue Clone II JEC. */
#include "rogue.h"
#include <locale.h>

int rogue_lang_is_japanese;
extern char *fruit, *unknown_command, *byebye_string;
extern char *curse_message, *left_or_right, *no_ring, *strange_feeling, *you_can_move_again;

/* Text language is independent of the locale used by curses for UTF-8. */
static int locale_is_japanese(void)
{
#ifdef _WIN32
    return rc2_win_japanese();
#else
    const char *name = getenv("LC_ALL");
    if (!name || !*name) name = getenv("LC_MESSAGES");
    if (!name || !*name) name = getenv("LANG");
    if (!name || !*name) name = getenv("LC_CTYPE");
    if (!name || !*name) name = setlocale(LC_MESSAGES, NULL);
    return name && !strncmp(name, "ja", 2) &&
        (!name[2] || strchr("_-.@", name[2]) != NULL);
#endif
}

static int is_default_fruit(const char *name)
{
    size_t n = strlen(name);
    while (n && name[n - 1] == ' ') --n;
    return (n == strlen("slime-mold") && !memcmp(name, "slime-mold", n)) ||
           (n == strlen("ネバネバかび") && !memcmp(name, "ネバネバかび", n));
}

void rogue_apply_language(void)
{
    /* Keep Clone II's trailing space convention; never write into literals
     * or into the smaller allocation for a user-supplied fruit name. */
    if (fruit && is_default_fruit(fruit))
        fruit = JSTR("ネバネバかび ", "slime-mold ");
    curse_message = JSTR("それはできない。のろわれているようだ。", "you can't, it appears to be cursed");
    left_or_right = JSTR("左手(L)、それとも右手(R)？", "left or right hand?");
    no_ring = JSTR("そちらの手には指輪をしていない。", "there's no ring on that hand");
    strange_feeling = JSTR("不思議な気分におそわれたが、すぐに消えていった。", "you have a strange feeling for a moment, then it passes");
    you_can_move_again = JSTR("また動けるようになった。", "you can move again");
    unknown_command = JSTR("コマンドが違います。", "unknown command");
    byebye_string = JSTR("了解、またね！", "Okay, bye bye!");
}

void rogue_set_language(int japanese)
{
    rogue_lang_is_japanese = japanese != 0;
    rogue_apply_language();
}

void rogue_detect_language(void)
{
#if DEFAULT_LANGUAGE == 1
    rogue_set_language(1);
#elif DEFAULT_LANGUAGE == 2
    rogue_set_language(0);
#else
    rogue_set_language(locale_is_japanese());
#endif
}

int rogue_set_initial_language(const char *value)
{
    size_t n = strcspn(value, ",");
    while (n && value[n - 1] == ' ') --n;
    if (n == 2 && !memcmp(value, "ja", 2)) rogue_set_language(1);
    else if (n == 2 && !memcmp(value, "en", 2)) rogue_set_language(0);
    else if (n == 4 && !memcmp(value, "auto", 4))
        rogue_set_language(locale_is_japanese());
    else return 0;
    return 1;
}

/* Keep the saved hunger state in its original ASCII form. */
char *rogue_hunger_text(const char *state)
{
    if (!strcmp(state, "hungry")) return JSTR("空腹", "hungry");
    if (!strcmp(state, "weak")) return JSTR("飢餓", "weak");
    if (!strcmp(state, "faint")) return JSTR("瀕死", "faint");
    return "";
}

/* Translate canonical names only for display. Saved data stays in English. */
char *rogue_local_name(char *en)
{
    static const struct { char *en, *ja; } names[] = {
        {"aquator", "水の怪物"},
        {"bat", "こうもり"},
        {"centaur", "ケンタウロス"},
        {"dragon", "ドラゴン"},
        {"emu", "エミュー"},
        {"venus fly-trap", "ハエトリグサ"},
        {"griffin", "グリフィン"},
        {"hobgoblin", "ホブゴブリン"},
        {"ice monster", "氷の怪物"},
        {"jabberwock", "ジャバウォック"},
        {"kestrel", "はやぶさ"},
        {"leprechaun", "レプラコーン"},
        {"medusa", "メデューサ"},
        {"nymph", "ニンフ"},
        {"orc", "オーク"},
        {"phantom", "幽霊"},
        {"quagga", "半シマウマ"},
        {"rattlesnake", "がらがらへび"},
        {"snake", "へび"},
        {"troll", "トロル"},
        {"black unicorn", "黒ユニコーン"},
        {"vampire", "ヴァンパイア"},
        {"wraith", "死霊"},
        {"xeroc", "ゼロック"},
        {"yeti", "イエティ"},
        {"zombie", "ゾンビ"},
        {"something", "何者か"},
        {"flame", "炎"},
        {"blue", "青い"},
        {"red", "赤い"},
        {"green", "緑の"},
        {"grey", "灰色の"},
        {"brown", "茶色の"},
        {"clear", "透明な"},
        {"pink", "ピンクの"},
        {"white", "白い"},
        {"purple", "紫の"},
        {"black", "黒い"},
        {"yellow", "黄色い"},
        {"plaid", "チェック柄の"},
        {"burgundy", "赤紫の"},
        {"beige", "ベージュ色の"},
        {"of increase strength", "強さが増す"},
        {"of restore strength", "強さが元にもどる"},
        {"of healing", "傷を治す"},
        {"of extra healing", "とてもよく傷を治す"},
        {"of poison", "毒の"},
        {"of raise level", "レベルが上がる"},
        {"of blindness", "目が見えなくなる"},
        {"of hallucination", "幻覚をおこす"},
        {"of detect monster", "怪物探知の"},
        {"of detect things", "物品探知の"},
        {"of confusion", "頭が混乱する"},
        {"of levitation", "空中に浮きあがる"},
        {"of haste self", "素早くなる"},
        {"of see invisible", "見えないものが見える"},
        {"of protect armor", "よろいを守る"},
        {"of hold monster", "怪物を封じこめる"},
        {"of enchant weapon", "武器に魔法をかける"},
        {"of enchant armor", "よろいに魔法をかける"},
        {"of identify", "持ちものの種類がわかる"},
        {"of teleportation", "テレポートする"},
        {"of sleep", "眠りにおちる"},
        {"of scare monster", "怪物を怖がらせる"},
        {"of remove curse", "のろいを解く"},
        {"of create monster", "怪物を作りだす"},
        {"of aggravate monster", "怪物を怒らせる"},
        {"of magic mapping", "魔法の地図の"},
        {"of confuse monster", "怪物を混乱させる"},
        {"short bow", "短弓"},
        {"darts", "投げ矢"},
        {"dart", "投げ矢"},
        {"arrows", "矢"},
        {"arrow", "矢"},
        {"daggers", "短剣"},
        {"dagger", "短剣"},
        {"shurikens", "手裏剣"},
        {"shuriken", "手裏剣"},
        {"mace", "つちほこ"},
        {"long sword", "長い剣"},
        {"two-handed sword", "両手持ちの剣"},
        {"leather armor", "革のよろい"},
        {"ring mail", "鉄環のよろい"},
        {"scale mail", "鱗のよろい"},
        {"chain mail", "鎖のよろい"},
        {"banded mail", "鉄片のよろい"},
        {"splint mail", "帯金のよろい"},
        {"plate mail", "全身のよろい"},
        {"of teleport away", "怪物を遠くに飛ばす"},
        {"of slow monster", "怪物を遅くする"},
        {"of invisibility", "怪物を見えなくする"},
        {"of polymorph", "変身させる"},
        {"of haste monster", "怪物を素早くする"},
        {"of magic missile", "魔法のミサイルの"},
        {"of cancellation", "魔力を封じる"},
        {"of do nothing", "役に立たない"},
        {"of stealth", "身を隠す"},
        {"of regeneration", "再生の"},
        {"of slow digestion", "消化が遅くなる"},
        {"of add strength", "強さが増す"},
        {"of sustain strength", "強さが減らない"},
        {"of dexterity", "機敏になる"},
        {"of adornment", "飾りものの"},
        {"of maintain armor", "よろいが丈夫になる"},
        {"of searching", "探索の"},
        {"steel", "鋼鉄"},
        {"bronze", "青銅"},
        {"gold", "金"},
        {"silver", "銀"},
        {"copper", "銅"},
        {"nickel", "ニッケル"},
        {"cobalt", "コバルト"},
        {"tin", "すず"},
        {"iron", "鉄"},
        {"magnesium", "マグネシウム"},
        {"chrome", "クロム"},
        {"carbon", "石炭"},
        {"platinum", "プラチナ"},
        {"silicon", "シリコン"},
        {"titanium", "チタン"},
        {"teak", "チーク"},
        {"oak", "樫"},
        {"cherry", "桜"},
        {"birch", "白樺"},
        {"pine", "松"},
        {"cedar", "杉"},
        {"redwood", "セコイア"},
        {"balsa", "バルサ"},
        {"ivory", "象牙"},
        {"walnut", "くるみ"},
        {"maple", "かえで"},
        {"mahogany", "マホガニー"},
        {"elm", "にれ"},
        {"palm", "やし"},
        {"wooden", "木"},
        {"diamond", "ダイヤ"},
        {"stibotantalite", "安タンタル石"},
        {"lapis-lazuli", "るり"},
        {"ruby", "ルビー"},
        {"emerald", "エメラルド"},
        {"sapphire", "サファイア"},
        {"amethyst", "アメジスト"},
        {"quartz", "水晶"},
        {"tiger-eye", "虎目石"},
        {"opal", "オパール"},
        {"agate", "めのう"},
        {"turquoise", "トルコ石"},
        {"pearl", "真珠"},
        {"garnet", "ざくろ石"},
        {"food", "食糧"},
        {"armor", "よろい"},
        {"ring", "指輪"},
        {"scroll", "巻き物"},
        {"scrolls", "巻き物"},
        {"potion", "水薬"},
        {"potions", "水薬"},
        {"staff", "つえ"},
        {"wand", "魔法の棒"},
        {"amulet", "魔除け"},
        {"unknown", "？？？"},
        {"trap door", "落とし戸のわな"},
        {"you fell down a trap", "わなの中に落ちた。"},
        {"bear trap", "とらばさみのわな"},
        {"you are caught in a bear trap", "とらばさみのわなにつかまった。"},
        {"teleport trap", "テレポートのわな"},
        {"teleport", "テレポートしてしまった。"},
        {"poison dart trap", "毒投げ矢のわな"},
        {"a small dart just hit you in the shoulder", "小さな投げ矢が飛んできて、肩にささった。"},
        {"sleeping gas trap", "眠りガスのわな"},
        {"a strange white mist envelops you and you fall asleep", "不思議な白いもやにつつまれ、眠り込んでしまった。"},
        {"rust trap", "さびつきのわな"},
        {"a gush of water hits you on the head", "ほとばしる水が頭から浴びせられた。"},
    };
    size_t n = strlen(en), i;
    if (!rogue_lang_is_japanese) return en;
    while (n && en[n-1] == ' ') --n;
    for (i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
        if (strlen(names[i].en) == n && !memcmp(en, names[i].en, n))
            return names[i].ja;
    return en;
}
