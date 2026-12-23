/* Screens from real play, driven through the same input as the Q2, as PPM. usage: shots OUTDIR */
#include "game.h"
#include <stdio.h>
#include <string.h>
static u32 px[WIDTH * HEIGHT];
static struct game g;
static const char *dir;
static void shot(const char *name) {
    char p[300]; snprintf(p, sizeof p, "%s/%s.ppm", dir, name);
    game_render(&g, px); FILE *f = fopen(p, "wb"); fprintf(f, "P6 %d %d 255\n", WIDTH, HEIGHT);
    for (int i = 0; i < WIDTH * HEIGHT; i++) { fputc(px[i] >> 16 & 255, f); fputc(px[i] >> 8 & 255, f); fputc(px[i] & 255, f); }
    fclose(f);
}
static void press(void) { game_input(&g, "k d 218"); game_input(&g, "k u 218"); g.wheel_lock = 0; }
static void back(void) { game_input(&g, "k d 170"); game_input(&g, "k u 170"); g.wheel_lock = 0; }
static int until(int ph, int max) { while (max-- && g.state == ST_PLAY && g.p.ph != ph) game_tick(&g); return g.state == ST_PLAY && g.p.ph == ph; }
int main(int argc, char **argv) {
    dir = argc > 1 ? argv[1] : "build";
    game_init(&g, 77); g.c.hints = HINT_ODDS;
    shot("title"); press(); shot("venue-1"); 
    g.venue = 3; g.c.unlocked = 5; g.c.bank = 4200; g.c.best_place[3] = 2; shot("venue-4"); g.venue = 7; shot("venue-8"); 
    int nth = 0; char n[64];
    for (int v = 0; v < VENUES; v++) {
        g.c.view = VIEW_PLAYER; g.c.bank = 1000000; g.c.speed = 1; game_begin(&g, v);
        for (int i = 0; i < 12; i++) game_tick(&g);
        if (v == 1) shot("deal");
        int award = 0, acted = 0, think = 0, size = 0, show = 0, you = 0, end = 0;
        for (int k = 0; k < 30000 && g.state == ST_PLAY; k++) {
            g.c.view = k / 900 & 1;
            game_tick(&g);
            const char *w = g.c.view ? "table" : "player"; int bit = 1 << g.c.view;
#define ONCE(flag, cond, tag) if ((cond) && !(flag & bit)) { flag |= bit; snprintf(n, sizeof n, "v%d-%s-%s", v + 1, w, tag); shot(n); }
            ONCE(think, g.p.ph == PH_THINK && g.p.t > 5 && g.p.k.t.nboard >= 3, "think");
            ONCE(acted, g.p.ph == PH_ACTED && g.p.focus && g.p.k.t.nboard >= 3 && g.p.k.t.seat[g.p.focus].last == ACT_RAISE, "raise");
            ONCE(award, g.p.ph == PH_AWARD && g.p.k.t.next == NEXT_SHOWDOWN, "award");
            ONCE(show, g.p.ph == PH_SHOW, "show");
            ONCE(end, g.p.ph == PH_END, "end");
            if (g.p.ph == PH_YOU) {
                game_tick(&g);
                ONCE(you, g.p.k.t.nboard >= 3, "you");
                if (hand_can_raise(&g.p.k.t, 0) && g.p.k.t.nboard && !(size & bit)) {
                    game_input(&g, "w -28"); press();
                    if (g.p.ph == PH_SIZE) { game_input(&g, "w -14"); game_input(&g, "w -14"); ONCE(size, 1, "size"); back(); game_input(&g, "w 28"); }
                }
                g.p.sel = hand_to_call(&g.p.k.t, 0) * 6 > g.p.k.t.seat[0].stack && !(nth++ % 3 == 0) ? CH_FOLD : CH_CALL; press();
            }
        }
        if (v == 0) shot("result");
        g.p.active = 0;
    }
    (void)until; g.state = ST_STATS; shot("stats"); g.state = ST_OPTIONS; g.row = 1; shot("options");
    for (int i = 0; i < HELP_PAGES; i++) { g.state = ST_HELP; g.page = i; snprintf(n, sizeof n, "help-%d", i + 1); shot(n); }
    game_begin(&g, 2); g.state = ST_PAUSE; g.row = 0; shot("pause"); g.state = ST_LEAVE; shot("leave"); 
    g.p.active = 0; g.p.k.place = 1; g.prize = 3300; g.unlocked_new = 1; g.state = ST_RESULT; shot("result-win");
    return 0;
}
