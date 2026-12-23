#pragma once
#include "poker.h"
/* The app around the poker: screens, input, pacing, career and saves. All
 * state is plain data in struct game; no pointers, no libc. */
enum { WIDTH = 375, HEIGHT = 320, TICK_HZ = 30 };
enum { KEY_CENTRE = 218, KEY_RETURN = 170, KEY_PLAY = 171 };
enum screen { ST_TITLE, ST_VENUES, ST_STATS, ST_OPTIONS, ST_HELP, ST_PLAY, ST_PAUSE, ST_LEAVE, ST_RESULT, ST_EXIT };
enum phase { PH_DEAL, PH_THINK, PH_YOU, PH_SIZE, PH_ACTED, PH_COLLECT, PH_BOARD, PH_SHOW, PH_AWARD, PH_END };
enum { VIEW_PLAYER, VIEW_TABLE };
enum { HINT_OFF, HINT_HAND, HINT_ODDS };
enum { SOUND_MUSIC, SOUND_GAME };                   /* the player keeps the sound / the game takes it */
enum { CH_FOLD, CH_CALL, CH_RAISE };                /* the three choices */
enum { OPT_VIEW, OPT_SPEED, OPT_HINTS, OPT_SOUND, OPT_RESET, OPT_COUNT };
enum { PAUSE_RESUME, PAUSE_VIEW, PAUSE_SPEED, PAUSE_HINTS, PAUSE_MENU, PAUSE_LEAVE, PAUSE_COUNT };
enum { M_CONTINUE, M_PLAY, M_STATS, M_OPTIONS, M_HELP, M_COUNT };
enum { HELP_PAGES = 5, START_BANK = 500 };
enum audio_status { AUDIO_IDLE, AUDIO_ASKING, AUDIO_ON, AUDIO_FAILED, AUDIO_UNAVAILABLE };

#include "sfx.h"

struct career {
    int bank;
    u8 unlocked, view, speed, hints, sound, pad[3];
    u8 best_place[VENUES];                          /* 0 never played */
    int hands, won, folded, showdowns, showdowns_won, tourneys, titles, cashes;
    int big_win, big_loss, streak, best_streak, earned;
    u32 best_hand; u8 best_cards[7], pad2;
};
struct play {
    int active;
    struct tourney k;
    int ph, t, dur, sel, bet_to, focus;
    struct award aw[MAX_AWARDS];
    int n_aw, aw_i, start_stack, out_first;         /* out_first: the place of the first to go out this hand */
    struct decision pend;
    u8 face[SEATS], shown[SEATS], out_who[SEATS];
    u8 skip, runout, counted, pad;
    int odds, odds_key;                             /* the cached win chance for the hint */
};
struct game {
    struct rng rng;
    struct career c;
    struct play p;
    int state, back, menu, row, venue, page, wheel, ticks, confirm, note, note_t;
    int prize, unlocked_new;                        /* shown on the result screen */
    int dirty, redraw, save_failed, audio_status;
    int wheel_pct;                                  /* Q2 Pod's Wheel Sensitivity, 10..200 */
    int wheel_rest, wheel_lock, spin;               /* ticks since it moved, ticks it is ignored, recent travel */
    int sound_given, sound_on;                      /* started with the sound (from the iPod Classic: Collection store): no music to give back */
    u8 sfx[16]; int n_sfx;
};
void game_init(struct game *g, u32 seed);
void game_input(struct game *g, const char *msg);
void game_wheel(struct game *g, int n);             /* 200 a turn, clockwise positive */
int wheel_setting(const char *config);              /* the sensitivity in /mnt/data/config.ini, 50 if unset */
void game_centre(struct game *g);
void game_return(struct game *g);
void game_tap(struct game *g, int x, int y);
void game_tick(struct game *g);
int game_wants_sound(const struct game *g);
void game_begin(struct game *g, int venue);
int game_menu_row(const struct game *g, int i);     /* title menu: the i-th row's M_*, -1 past the end */
void sfx(struct game *g, int id);
const char *speed_name(int speed);

/* fonts, text and pictures: render.c */
void game_render(struct game *g, u32 *px);          /* WIDTH x HEIGHT, 0xffRRGGBB */

/* the save file: a checked copy of the career and the tournament in progress */
struct save { u32 magic, career_size, play_size; struct career c; struct play p; u32 seed, check; };
void save_pack(const struct game *g, struct save *s);
int save_unpack(struct game *g, const struct save *s, int bytes);
