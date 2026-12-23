/* The whole game played through its input, on the host: every screen, both
 * views, saves, and that nothing is ever left stuck. */
#include "assets.h"
#include "game.h"
#include "mixer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); exit(1); } } while (0)
void game_tests(void);
static u32 px[WIDTH * HEIGHT + 64];
static struct game g, h;
static void press(void) { game_input(&g, "k d 218"); game_input(&g, "k u 218"); g.wheel_lock = 0; }
static void back(void) { game_input(&g, "k d 170"); game_input(&g, "k u 170"); g.wheel_lock = 0; }
static void draw(void) {
    for (int i = 0; i < 64; i++) px[WIDTH * HEIGHT + i] = 0xabcdef;
    game_render(&g, px);
    for (int i = 0; i < 64; i++) CHECK(px[WIDTH * HEIGHT + i] == 0xabcdef);
    for (int i = 0; i < WIDTH * HEIGHT; i++) CHECK(px[i] >> 24 == 255);        /* see-through pixels show black on the Q2 */
}
static void menus(void) {
    game_init(&g, 5); draw();
    CHECK(g.state == ST_TITLE && game_menu_row(&g, 0) == M_PLAY && g.c.bank == START_BANK);
    game_input(&g, "w -300"); game_input(&g, "w -300"); draw();
    for (int i = 0; i < 5; i++) game_input(&g, "w -28");
    CHECK(game_menu_row(&g, g.menu) == M_HELP);
    press(); CHECK(g.state == ST_HELP); for (int i = 0; i < HELP_PAGES; i++) { draw(); press(); } CHECK(g.state == ST_TITLE);
    game_input(&g, "w 28"); press(); CHECK(g.state == ST_OPTIONS); draw();
    press(); CHECK(g.c.view == VIEW_TABLE); press(); CHECK(g.c.view == VIEW_PLAYER);
    game_input(&g, "w -28"); press(); CHECK(g.c.speed == 2);
    for (int i = 0; i < 3; i++) game_input(&g, "w -28");
    g.c.bank = 9; press(); CHECK(g.c.bank == 9); press(); CHECK(g.c.bank == START_BANK && g.c.speed == 2);   /* asks first; keeps options */
    back(); CHECK(g.state == ST_TITLE);
    g.menu = 0; press(); CHECK(g.state == ST_VENUES); draw();
    game_input(&g, "w -28"); press(); CHECK(g.state == ST_VENUES && g.venue == 1 && g.c.bank == START_BANK); draw();    /* locked */
    game_input(&g, "w 28"); press(); CHECK(g.state == ST_PLAY && g.c.bank == START_BANK - venues[0].buyin);
    static const char *const junk[] = { "", "w", "w ", "w x", "k", "k d", "k d ", "k x 218", "t u 5", "t u 9999 -40", "w 99999999", "zz 1", "k d 99999999999" };
    for (unsigned i = 0; i < sizeof junk / sizeof *junk; i++) game_input(&g, junk[i]);
    CHECK(g.state == ST_PLAY); draw();
    back(); CHECK(g.state == ST_PAUSE); draw(); back(); CHECK(g.state == ST_PLAY);
    back(); for (int i = 0; i < 4; i++) game_input(&g, "w -28");
    press(); CHECK(g.state == ST_TITLE && game_menu_row(&g, 0) == M_CONTINUE); draw();
    press(); CHECK(g.state == ST_PLAY);
    back(); for (int i = 0; i < 5; i++) game_input(&g, "w -28");
    press(); CHECK(g.state == ST_LEAVE); draw(); press(); CHECK(g.state == ST_PAUSE);
    press(); game_input(&g, "w -28"); press(); CHECK(g.state == ST_TITLE && !g.p.active);
    back(); CHECK(g.state == ST_EXIT);
}
/* the wheel keeps to Q2 Pod's own pace and setting */
static int turn_steps(int pct, int msg) {               /* venues passed in one slow turn of 200 units */
    game_init(&g, 4); g.wheel_pct = pct; g.state = ST_VENUES;
    for (int i = 0; i < 200 / msg; i++) { game_wheel(&g, msg); game_tick(&g); }
    return g.venue;
}
static void wheel(void) {
    CHECK(turn_steps(50, 4) == 7 && turn_steps(50, 1) == 7 && turn_steps(20, 4) == 2 && turn_steps(100, 2) == 7);
    game_init(&g, 4); g.state = ST_VENUES;
    for (int i = 0; i < 20; i++) { game_wheel(&g, 9); for (int k = 0; k < TICK_HZ; k++) game_tick(&g); }
    CHECK(g.venue == 0);                                /* nudges with rests between */
    game_input(&g, "k d 170"); game_input(&g, "w -28"); CHECK(g.venue == 0);          /* brushed while pressing */
    for (int k = 0; k < TICK_HZ / 5; k++) game_tick(&g);
    game_input(&g, "w -28"); CHECK(g.venue == 1);
    CHECK(wheel_setting("") == 50 && wheel_setting("[IPOD]\nWHEELSENSITIVITY=90\n") == 50 && wheel_setting("[Q2POD]\nX=1\nWHEELSENSITIVITY = 30\n[Z]\n") == 30);
    CHECK(wheel_setting("[Q2POD]\nWHEELSENSITIVITY=900") == 50 && wheel_setting("[Q2POD]\nWHEELSENSITIVITYX=90\nWHEELSENSITIVITY=200") == 200);
    /* a slow turn sizes a bet in small steps, a quick one in big ones */
    game_init(&g, 8); game_begin(&g, 0); while (g.p.ph != PH_YOU) game_tick(&g);
    g.p.sel = CH_RAISE; press(); CHECK(g.p.ph == PH_SIZE);
    int from = g.p.bet_to; for (int i = 0; i < 50; i++) { game_wheel(&g, 4); game_tick(&g); }
    int slow = g.p.bet_to - from; from = g.p.bet_to; for (int i = 0; i < 5; i++) { game_wheel(&g, 40); game_tick(&g); }
    CHECK(slow == 14 * g.p.k.t.bb / 2 && g.p.bet_to - from > 2 * slow);
}
/* started from the store: the sound is ours, on, and Play/Pause has no music to go back to */
static void given_sound(void) {
    game_init(&g, 6); CHECK(!game_wants_sound(&g));
    g.sound_given = g.sound_on = 1; CHECK(game_wants_sound(&g));
    game_input(&g, "k u 171"); CHECK(game_wants_sound(&g) && !g.note_t);
    g.state = ST_OPTIONS; g.row = OPT_SOUND; draw(); press(); CHECK(!game_wants_sound(&g) && g.c.sound == SOUND_MUSIC); draw();
    press(); CHECK(game_wants_sound(&g));
    g.sound_given = 0; press(); CHECK(g.c.sound == SOUND_GAME && game_wants_sound(&g)); game_input(&g, "k u 171"); CHECK(!game_wants_sound(&g));
}
static void betting(void) {
    game_init(&g, 8); g.c.speed = 3; game_begin(&g, 0);
    int sized = 0, folded = 0;
    for (int k = 0; k < 200000 && (!sized || !folded); k++) {
        if (g.state != ST_PLAY) { g.c.bank = 500; game_begin(&g, 0); }
        game_tick(&g);
        struct table *t = &g.p.k.t;
        if (g.p.ph != PH_YOU) continue;
        CHECK(t->to_act == 0 && g.p.sel == CH_CALL);
        if (!hand_to_call(t, 0)) { game_input(&g, "w 28"); CHECK(g.p.sel == CH_CALL); }     /* no folding when checking is free */
        if (hand_can_raise(t, 0) && hand_min_to(t, 0) < hand_max_to(t, 0) && !sized) {
            game_input(&g, "w -28"); CHECK(g.p.sel == CH_RAISE); press(); CHECK(g.p.ph == PH_SIZE);
            int min = g.p.bet_to; CHECK(min == hand_min_to(t, 0));
            game_input(&g, "w 14"); CHECK(g.p.bet_to == min);
            game_input(&g, "w -14"); CHECK(g.p.bet_to > min || min == hand_max_to(t, 0));
            for (int i = 0; i < 400; i++) game_input(&g, "w -40");
            CHECK(g.p.bet_to == hand_max_to(t, 0)); draw();
            for (int i = 0; i < 400; i++) game_input(&g, "w 40");
            CHECK(g.p.bet_to == min); draw();
            back(); CHECK(g.p.ph == PH_YOU); press(); CHECK(g.p.ph == PH_SIZE);
            game_input(&g, "w -14"); int to = g.p.bet_to; press(); CHECK(t->seat[0].bet == to && t->current == to && g.p.ph == PH_ACTED); sized = 1;
        } else if (hand_to_call(t, 0) && !folded) { game_input(&g, "w 28"); CHECK(g.p.sel == CH_FOLD); press(); CHECK(t->seat[0].folded); folded = 1; }
        else press();
    }
    CHECK(sized && folded);
}
/* play careers with random presses; reload the save now and then and carry on identically */
static void careers(void) {
    struct rng r = { 31 }; static struct save s;
    int results = 0, first = 0, titles = 0, reloads = 0, skips = 0; long ticks = 0;
    game_init(&g, 1234);
    while (results < 60) {
        CHECK(ticks++ < 4000000);
        if (g.state != ST_PLAY) {
            if (g.state == ST_RESULT) {
                results++; draw(); titles += g.p.k.place == 1; first += g.unlocked_new;
                CHECK(!g.p.active && g.c.bank >= venues[0].buyin);
                CHECK(g.p.k.place >= 1 && g.p.k.place <= venues[g.p.k.venue].players);
                press();
            }
            CHECK(g.state == ST_VENUES || g.state == ST_TITLE);
            g.state = ST_VENUES; g.c.speed = (u8)rng_below(&r, 4); g.c.view = (u8)rng_below(&r, 2); g.c.hints = (u8)rng_below(&r, 3);
            g.c.unlocked = VENUES; g.c.bank = 100000; g.venue = results % VENUES; press(); CHECK(g.state == ST_PLAY);
        }
        game_tick(&g);
        if (g.state != ST_PLAY) continue;
        if (rng_below(&r, 40) == 0) draw();
        if (g.p.ph == PH_YOU) {
            struct table *t = &g.p.k.t;
            if (rng_below(&r, 12) == 0) {                                     /* power off here */
                save_pack(&g, &s); game_init(&h, 1); CHECK(save_unpack(&h, &s, sizeof s)); reloads++;
                CHECK(!memcmp(&h.p, &g.p, sizeof g.p) && !memcmp(&h.c, &g.c, sizeof g.c));
                g = h; g.state = ST_TITLE; g.menu = 0; press(); CHECK(g.state == ST_PLAY && g.p.ph == PH_YOU);
            }
            int c = rng_below(&r, 10);
            g.p.sel = c < 2 && hand_to_call(t, 0) ? CH_FOLD : c < 8 ? CH_CALL : hand_can_raise(t, 0) ? CH_RAISE : CH_CALL;
            press();
            if (g.p.ph == PH_SIZE) { for (int i = rng_below(&r, 6); i--;) game_input(&g, "w -14"); press(); }
        } else if (rng_below(&r, 60) == 0) { skips++; press(); }
    }
    CHECK(reloads > 20 && skips > 20 && g.c.hands > 300 && g.c.tourneys >= 60 && g.c.showdowns >= g.c.showdowns_won && g.c.best_hand);
    printf("careers: %d tournaments, %d hands, %d titles, %d reloads, %ld ticks\n", results, g.c.hands, titles, reloads, ticks);
    (void)first;
    /* damage is noticed */
    save_pack(&g, &s); ((u8 *)&s)[100] ^= 1; CHECK(!save_unpack(&h, &s, sizeof s)); ((u8 *)&s)[100] ^= 1; CHECK(!save_unpack(&h, &s, sizeof s - 1)); CHECK(save_unpack(&h, &s, sizeof s));
}
static void prizes(void) {
    for (int v = 0; v < VENUES; v++) {
        int sum = 0; for (int i = 0; i < 4; i++) { sum += venues[v].prize[i]; if (i) CHECK(venues[v].prize[i] <= venues[v].prize[i - 1]); }
        CHECK(sum <= venues[v].players * venues[v].buyin && venues[v].players <= MAX_PLAYERS);
    }
    /* winning opens the next venue, once */
    game_init(&g, 3); game_begin(&g, 0); g.p.k.left = 2; for (int i = 1; i < SEATS; i++) if (g.p.k.t.seat[i].who != NOBODY && i != 4) { g.p.k.t.seat[4].stack += g.p.k.t.seat[i].stack; g.p.k.t.seat[i].who = NOBODY; g.p.k.t.seat[i].in = 0; }
    for (int i = 0; i < SEATS; i++) { struct seat *s = &g.p.k.t.seat[i]; if (i && i != 4) continue; s->in = 1; s->folded = i != 0; s->put = i ? s->stack + s->put : s->put; if (i) s->stack = 0; }
    g.p.k.t.seat[0].put = g.p.k.t.seat[4].put;      /* matched, then folded: nothing to hand back */
    g.p.k.t.next = NEXT_WON; g.p.ph = PH_COLLECT; g.p.t = g.p.dur = 1;
    for (int i = 0; i < 400 && g.state == ST_PLAY; i++) game_tick(&g);
    CHECK(g.state == ST_RESULT && g.p.k.place == 1 && g.prize == venues[0].prize[0] && g.c.unlocked == 2 && g.unlocked_new && g.c.titles == 1);
    CHECK(g.c.bank == START_BANK - venues[0].buyin + venues[0].prize[0]);
}
static void sounds(void) {
    static short out[2 * 4096]; int loud = 0;
    mixer_init("sound/"); mixer_settings(1, 0, 0);
    for (int id = 1; id < SFX_COUNT; id++) { CHECK(mixer_loaded(id) > 0); mixer_event(id); }
    mixer_event(0); mixer_event(200);
    for (int k = 0; k < 40; k++) { mixer_render(out, 4096); for (int i = 0; i < 8192; i++) loud |= abs(out[i]) > 1000; }
    CHECK(loud); for (int i = 0; i < 8192; i++) CHECK(!out[i]);                /* and it ends in silence */
}
void game_tests(void) { menus(); wheel(); given_sound(); betting(); prizes(); careers(); sounds(); }
