/* Runtime language selection for Rogue Clone II JEC. */
#ifndef RC2_LANGUAGE_H
#define RC2_LANGUAGE_H
#ifndef DEFAULT_LANGUAGE
#define DEFAULT_LANGUAGE 0
#endif
#if DEFAULT_LANGUAGE < 0 || DEFAULT_LANGUAGE > 2
#error DEFAULT_LANGUAGE must be 0 (auto), 1 (Japanese), or 2 (English)
#endif
extern int rogue_lang_is_japanese;
#define JSTR(ja, en) (rogue_lang_is_japanese ? (ja) : (en))
void rogue_detect_language(void);
int rogue_set_initial_language(const char *value);
void rogue_set_language(int japanese);
void rogue_apply_language(void);
void select_language(void);
char *rogue_hunger_text(const char *state);
char *rogue_local_name(char *en);
#endif
