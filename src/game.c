#include "game.h"

/* ---- small things ---- */
void sfx(struct game *g, int id) { if (g->n_sfx < (int)sizeof g->sfx) g->sfx[g->n_sfx++] = (u8)id; }
int game_wants_sound(const struct game *g) { return g->sound_given ? g->sound_on : g->c.sound == SOUND_GAME; }
const char *speed_name(int s) { static const char *const n[] = { "Slow", "Normal", "Fast", "Fastest" }; return n[s & 3]; }
static void zero(void *p, unsigned n) { for (u8 *b = p; n--;) *b++ = 0; }
static struct table *T(struct game *g) { return &g->p.k.t; }
static struct seat *me(struct game *g) { return &g->p.k.t.seat[0]; }        /* you always sit in seat 0 */
static int in_hand(const struct seat *s) { return s->in && !s->folded; }

static void reset_career(struct game *g) {
    u8 view = g->c.view, speed = g->c.speed, hints = g->c.hints, sound = g->c.sound;
    zero(&g->c, sizeof g->c); zero(&g->p, sizeof g->p);
    g->c.bank = START_BANK; g->c.unlocked = 1;
    g->c.view = view; g->c.speed = speed; g->c.hints = hints; g->c.sound = sound;
}
void game_init(struct game *g, u32 seed) {
    zero(g, sizeof *g);
    g->rng.s = seed ? seed : 1;
    for (int i = 0; i < 8; i++) rng_next(&g->rng);
    g->wheel_pct = 50;
    g->c.speed = 1; g->c.hints = HINT_HAND;
    reset_career(g);
    g->redraw = 1;
}
int game_menu_row(const struct game *g, int i) {
    int r = i + (g->p.active ? 0 : 1);
    return i >= 0 && r < M_COUNT ? r : -1;
}
static void go(struct game *g, int state) { g->state = state; g->wheel = 0; g->confirm = 0; g->redraw = 1; }

/* ---- pacing: ticks for each step at each opponent speed ---- */
static int pace(const struct game *g, int slow) {
    static const u8 part[] = { 150, 100, 45, 12 };
    if (g->p.skip) return 1;
    int n = slow * part[g->c.speed & 3] / 100;
    return n ? n : 1;
}
static void phase(struct game *g, int ph, int dur) { g->p.ph = ph; g->p.t = 0; g->p.dur = dur; g->redraw = 1; }

static void next_step(struct game *g);
static void begin_hand(struct game *g) {
    struct play *p = &g->p;
    p->skip = p->runout = p->counted = 0; p->n_aw = 0; p->aw_i = 0;
    p->start_stack = me(g)->stack;
    int stack = me(g)->stack;
    tourney_deal(&p->k, &g->rng);
    (void)stack;
    for (int i = 0; i < SEATS; i++) { p->face[i] = F_NEUTRAL; p->shown[i] = 0; }
    p->focus = T(g)->to_act > 0 ? T(g)->to_act : 0;
    if (!p->focus) for (int i = 1; i < SEATS; i++) if (T(g)->seat[i].in) p->focus = i;
    p->odds_key = -1;
    phase(g, PH_DEAL, pace(g, 6 + 4 * table_players(T(g))));
    sfx(g, SFX_DEAL);
    g->dirty = 1;
}
void game_begin(struct game *g, int venue) {
    g->c.bank -= venues[venue].buyin;
    g->c.tourneys++;
    zero(&g->p, sizeof g->p);
    g->p.active = 1;
    tourney_start(&g->p.k, venue, &g->rng);
    begin_hand(g);
    go(g, ST_PLAY);
}

/* what a player's face gives away while deciding: sharper venues leak less */
static int tell(struct game *g, int s, int mood) {
    const struct person *q = &people[T(g)->seat[s].who % CHARS];
    int leak = 78 - g->p.k.venue * 5 - q->skill / 5;
    if (mood > 0 && rng_below(&g->rng, 100) < leak) return q->tell_strong;
    if (mood < 0 && rng_below(&g->rng, 100) < leak) return q->tell_bluff;
    return rng_below(&g->rng, 100) < 8 ? F_LOOK + rng_below(&g->rng, 3) : F_NEUTRAL;
}
static void count_hand(struct game *g) {            /* career numbers, once a hand */
    struct play *p = &g->p; struct career *c = &g->c; struct seat *m = me(g);
    if (p->counted) return;
    p->counted = 1;
    int gain = m->stack - p->start_stack, won = 0;
    for (int i = 0; i < p->n_aw; i++) for (int k = 0; k < p->aw[i].n; k++) won |= p->aw[i].seat[k] == 0;
    c->hands++;
    if (m->folded) c->folded++;
    if (won) { c->won++; if (++c->streak > c->best_streak) c->best_streak = c->streak; } else c->streak = 0;
    if (gain > c->big_win) c->big_win = gain;
    if (-gain > c->big_loss) c->big_loss = -gain;
    if (hand_shown(T(g), 0)) {
        c->showdowns++; c->showdowns_won += won;
        u8 h[7] = { m->hole[0], m->hole[1] };
        for (int i = 0; i < 5; i++) h[2 + i] = T(g)->board[i];
        u32 v = eval_cards(h, 7);
        if (v > c->best_hand) { c->best_hand = v; for (int i = 0; i < 7; i++) c->best_cards[i] = h[i]; }
    }
}
static void show_award(struct game *g) {
    struct play *p = &g->p;
    const struct award *a = &p->aw[p->aw_i];
    int mine = 0;
    for (int i = 0; i < SEATS; i++) if (in_hand(&T(g)->seat[i])) p->face[i] = F_SAD;
    for (int i = 0; i < a->n; i++) { p->face[a->seat[i]] = F_JOY; mine |= a->seat[i] == 0; }
    if (a->seat[0]) p->focus = a->seat[0];
    sfx(g, SFX_POT);
    if (mine) sfx(g, SFX_WIN); else if (hand_shown(T(g), 0)) sfx(g, SFX_LOSE);
    int skip = p->skip; p->skip = 0;                /* always see who won, briefly if you had folded */
    phase(g, PH_AWARD, skip || g->c.speed == 3 ? 26 : g->c.speed == 2 ? 45 : g->c.speed == 1 ? 80 : 120);
    p->skip = (u8)skip;
}
static void finish_hand(struct game *g) {
    struct play *p = &g->p;
    if (T(g)->next == NEXT_SHOWDOWN) for (int i = 0; i < SEATS; i++) p->shown[i] = (u8)in_hand(&T(g)->seat[i]);
    p->n_aw = hand_finish(T(g), p->aw); p->aw_i = 0;
    count_hand(g);
    show_award(g);
}
static void result(struct game *g) {
    struct play *p = &g->p; struct career *c = &g->c;
    int v = p->k.venue, place = p->k.place;
    g->prize = venue_prize(v, place); g->unlocked_new = 0;
    c->bank += g->prize; c->earned += g->prize;
    if (g->prize) { c->cashes++; sfx(g, SFX_TROPHY); } else sfx(g, SFX_OUT);
    if (place == 1) { c->titles++; if (c->unlocked == v + 1 && c->unlocked < VENUES) { c->unlocked++; g->unlocked_new = 1; } }
    if (!c->best_place[v] || place < c->best_place[v]) c->best_place[v] = (u8)place;
    if (c->bank < venues[0].buyin) c->bank = venues[0].buyin;      /* someone always lends you a buy-in */
    p->active = 0;
    g->venue = g->unlocked_new ? v + 1 : v;
    go(g, ST_RESULT);
    g->dirty = 1;
}
static void end_hand(struct game *g) {
    struct play *p = &g->p;
    u8 who[SEATS];
    for (int i = 0; i < SEATS; i++) who[i] = T(g)->seat[i].who;
    int left = p->k.left;
    tourney_after(&p->k, &g->rng);
    p->out_first = left;
    for (int i = 0; i < p->k.n_bust; i++) p->out_who[i] = who[p->k.bust[i]];
    if (p->k.place) { result(g); return; }
    g->dirty = 1;
    if (p->k.n_bust || p->k.n_moved) {
        if (p->k.n_bust) sfx(g, SFX_OUT);
        p->skip = 0;
        phase(g, PH_END, pace(g, 60) + 20);
    } else begin_hand(g);
}
static void next_step(struct game *g) {             /* look at the table and choose the next phase */
    struct play *p = &g->p; struct table *t = T(g);
    switch (t->next) {
    case NEXT_ACT:
        if (t->to_act == 0) {
            p->sel = CH_CALL; p->skip = 0;
            if (t->aggressor > 0 && in_hand(&t->seat[t->aggressor])) p->focus = t->aggressor;
            phase(g, PH_YOU, 0);
            sfx(g, SFX_TURN); g->dirty = 1;
        } else {
            p->focus = t->to_act;
            p->pend = ai_decide(t, t->to_act, &g->rng, p->k.venue);
            p->face[t->to_act] = (u8)tell(g, t->to_act, p->pend.mood);
            /* hard choices take a little longer; the length itself says nothing about the cards */
            phase(g, PH_THINK, pace(g, 16 + rng_below(&g->rng, 16) + (t->raises > 1 ? 10 : 0)));
        }
        break;
    case NEXT_STREET: {
        int movers = 0;
        for (int i = 0; i < SEATS; i++) movers += in_hand(&t->seat[i]) && !t->seat[i].allin;
        if (movers <= 1 && table_live(t) > 1) {     /* no more betting: turn the cards over and deal it out */
            p->runout = 1;
            for (int i = 0; i < SEATS; i++) p->shown[i] = (u8)in_hand(&t->seat[i]);
        }
        phase(g, PH_COLLECT, pace(g, 14));
        break;
    }
    case NEXT_SHOWDOWN:
        for (int i = 0; i < SEATS; i++) p->shown[i] = (u8)in_hand(&t->seat[i]);
        sfx(g, SFX_FLIP);
        phase(g, PH_SHOW, pace(g, 34));
        break;
    case NEXT_WON:
        phase(g, PH_COLLECT, pace(g, 14));
        break;
    }
}
static void act(struct game *g, int action, int to) {
    struct table *t = T(g);
    int s = t->to_act;
    hand_act(t, action, to);
    int last = t->seat[s].last;
    sfx(g, last == ACT_FOLD ? SFX_FOLD : last == ACT_CHECK ? SFX_CHECK : last == ACT_ALLIN ? SFX_ALLIN : last == ACT_CALL ? SFX_CHIPS : SFX_RAISE);
    g->p.odds_key = -1;
    phase(g, PH_ACTED, s ? pace(g, 20) : pace(g, 10));
}
static void phase_done(struct game *g) {
    struct play *p = &g->p; struct table *t = T(g);
    switch (p->ph) {
    case PH_DEAL: next_step(g); break;
    case PH_THINK: act(g, p->pend.action, p->pend.to); break;
    case PH_ACTED:
        for (int i = 1; i < SEATS; i++) p->face[i] = F_NEUTRAL;
        next_step(g);
        break;
    case PH_COLLECT:
        if (t->next == NEXT_WON) { finish_hand(g); break; }
        hand_street(t); p->odds_key = -1;
        sfx(g, SFX_FLIP);
        phase(g, PH_BOARD, pace(g, p->runout ? 40 : 16));
        break;
    case PH_BOARD: next_step(g); break;
    case PH_SHOW: finish_hand(g); break;
    case PH_AWARD:
        if (++p->aw_i < p->n_aw) show_award(g); else { p->aw_i = p->n_aw - 1; end_hand(g); }
        break;
    case PH_END: begin_hand(g); break;
    default: break;
    }
}
static void odds_hint(struct game *g) {             /* worked out once per street, then cached */
    struct play *p = &g->p; struct table *t = T(g);
    if (g->c.hints != HINT_ODDS || !in_hand(me(g)) || p->runout) return;
    int key = t->nboard * 16 + table_live(t);
    if (p->odds_key == key) return;
    int respect = t->raises * 120;
    p->odds = equity(t, 0, table_live(t) - 1, 260, &g->rng, respect > 500 ? 500 : respect);
    p->odds_key = key; g->redraw = 1;
}
void game_tick(struct game *g) {
    g->ticks++;
    if (g->wheel_lock) g->wheel_lock--;
    if (++g->wheel_rest > TICK_HZ / 2) g->wheel = 0;      /* stopped short: small nudges never add up to a step */
    g->spin -= (g->spin + 3) / 4;                         /* travel over the last eighth of a second or so */
    if (g->note_t && !--g->note_t) g->redraw = 1;
    if (g->state != ST_PLAY) return;
    struct play *p = &g->p;
    p->t++;
    if (p->ph == PH_YOU || p->ph == PH_SIZE) { odds_hint(g); if (g->ticks % 4 == 0) g->redraw = 1; return; }
    g->redraw = 1;
    /* with everything on skip, run several steps at once */
    for (int i = 0; i < 6 && g->state == ST_PLAY; i++) {
        if (p->t < p->dur) break;
        phase_done(g);
        if (!p->skip) break;
        p->t++;
    }
}

/* ---- input ---- */
static int turn(int v, int step, int n, int wrap) {
    v += step;
    if (wrap) return ((v % n) + n) % n;
    return v < 0 ? 0 : v >= n ? n - 1 : v;
}
static void select_sound(struct game *g) { sfx(g, SFX_SELECT); }
static int choice_ok(struct game *g, int c) {
    struct table *t = T(g);
    if (c == CH_FOLD) return hand_to_call(t, 0) > 0;     /* checking is free: no point folding */
    if (c == CH_RAISE) return hand_can_raise(t, 0);
    return 1;
}
static void size_step(struct game *g, int steps, int quick) {
    struct table *t = T(g);
    int min = hand_min_to(t, 0), max = hand_max_to(t, 0), unit = t->bb / 2;
    if (unit < CHIP) unit = CHIP;
    unit -= unit % CHIP;
    if (quick) unit *= 4;                                 /* a quick spin covers more */
    int v = g->p.bet_to, was = v;
    if (v == max && steps < 0) { v -= (v - min) % unit ? (v - min) % unit : unit; steps++; }
    v += steps * unit;
    g->p.bet_to = v < min ? min : v > max ? max : v;
    if (g->p.bet_to != was) sfx(g, SFX_TICK);
}
/* Q2 Pod's own menus take a step per 28 units (200 a turn) at its default sensitivity of 50%.
 * Menus and actions here do the same; a bet size, a longer scale, takes twice the steps. */
int wheel_setting(const char *c) {
    static const char sec[] = "[Q2POD]", key[] = "WHEELSENSITIVITY";
    int in = 0;
    while (*c) {
        int i = 0;
        while (*c == ' ' || *c == '\t') c++;
        if (*c == '[') { while (sec[i] && c[i] == sec[i]) i++; in = !sec[i]; }
        else if (in) {
            while (key[i] && c[i] == key[i]) i++;
            if (!key[i]) {
                const char *p = c + i; int v = 0;
                while (*p == ' ' || *p == '\t') p++;
                if (*p == '=') {
                    p++; while (*p == ' ' || *p == '\t') p++;
                    while (*p >= '0' && *p <= '9' && v < 1000) v = v * 10 + (*p++ - '0');
                    if (v >= 10 && v <= 200) return v;
                }
            }
        }
        while (*c && *c != '\n') c++;
        if (*c) c++;
    }
    return 50;
}
static void wheel_hold(struct game *g) { g->wheel = 0; g->wheel_lock = TICK_HZ / 5; }   /* a press that brushes the wheel moves nothing */
void game_wheel(struct game *g, int n) {
    if (g->wheel_lock) return;
    int sizing = g->state == ST_PLAY && g->p.ph == PH_SIZE, per = (sizing ? 700 : 1400) / g->wheel_pct;
    if (per < 3) per = 3;
    g->wheel_rest = 0;
    if ((n > 0) != (g->spin > 0)) g->spin = 0;
    g->spin += n;
    if ((n > 0) != (g->wheel > 0)) g->wheel = 0;          /* turned back: start fresh */
    g->wheel += n;
    int step = g->wheel / per;
    if (!step) return;
    g->wheel -= step * per; g->redraw = 1;
    int one = step > 0 ? 1 : -1, was;
    switch (g->state) {
    case ST_TITLE: was = g->menu; g->menu = turn(g->menu, one, M_COUNT - !g->p.active, 0); if (was != g->menu) sfx(g, SFX_TICK); break;
    case ST_VENUES: was = g->venue; g->venue = turn(g->venue, one, VENUES, 0); if (was != g->venue) sfx(g, SFX_TICK); g->wheel = 0; g->confirm = 0; break;
    case ST_OPTIONS: was = g->row; g->row = turn(g->row, one, OPT_COUNT, 0); g->confirm = 0; if (was != g->row) sfx(g, SFX_TICK); break;
    case ST_PAUSE: was = g->row; g->row = turn(g->row, one, PAUSE_COUNT, 0); if (was != g->row) sfx(g, SFX_TICK); break;
    case ST_LEAVE: g->row = one > 0; sfx(g, SFX_TICK); break;
    case ST_HELP: was = g->page; g->page = turn(g->page, one, HELP_PAGES, 0); if (was != g->page) sfx(g, SFX_TICK); g->wheel = 0; break;
    case ST_PLAY:
        if (g->p.ph == PH_YOU) {
            int c = g->p.sel;
            do c += one; while (c >= CH_FOLD && c <= CH_RAISE && !choice_ok(g, c));
            if (c >= CH_FOLD && c <= CH_RAISE) { g->p.sel = c; sfx(g, SFX_TICK); }
        } else if (g->p.ph == PH_SIZE) size_step(g, step, g->spin > 36 || g->spin < -36);
        break;
    default: break;
    }
}
static void say(struct game *g, int note) { g->note = note; g->note_t = 75; g->redraw = 1; }
static void choose(struct game *g) {
    struct table *t = T(g);
    switch (g->p.sel) {
    case CH_FOLD: if (hand_to_call(t, 0)) act(g, ACT_FOLD, 0); break;
    case CH_CALL: act(g, ACT_CALL, 0); break;
    case CH_RAISE:
        if (!hand_can_raise(t, 0)) break;
        g->p.bet_to = hand_min_to(t, 0);
        if (g->p.bet_to >= hand_max_to(t, 0)) act(g, ACT_RAISE, g->p.bet_to);     /* only all in is possible */
        else { select_sound(g); phase(g, PH_SIZE, 0); }
        break;
    }
}
static void change(struct game *g, int opt) {
    struct career *c = &g->c;
    if (opt == OPT_VIEW) c->view = !c->view;
    if (opt == OPT_SPEED) c->speed = (u8)((c->speed + 1) & 3);
    if (opt == OPT_HINTS) { c->hints = (u8)((c->hints + 1) % 3); g->p.odds_key = -1; }
    if (opt == OPT_SOUND) { if (g->sound_given) g->sound_on = !g->sound_on; else c->sound = !c->sound; }
    g->dirty = 1; select_sound(g);
}
void game_centre(struct game *g) {
    g->redraw = 1;
    switch (g->state) {
    case ST_TITLE:
        select_sound(g);
        switch (game_menu_row(g, g->menu)) {
        case M_CONTINUE: go(g, ST_PLAY); break;
        case M_PLAY: go(g, ST_VENUES); break;
        case M_STATS: go(g, ST_STATS); break;
        case M_OPTIONS: g->row = 0; go(g, ST_OPTIONS); break;
        case M_HELP: g->page = 0; go(g, ST_HELP); break;
        }
        break;
    case ST_VENUES:
        if (g->venue >= g->c.unlocked) { sfx(g, SFX_BACK); say(g, 1); break; }
        if (g->c.bank < venues[g->venue].buyin) { sfx(g, SFX_BACK); say(g, 2); break; }
        if (g->p.active && !g->confirm) { g->confirm = 1; break; }        /* a new one ends the one in progress */
        select_sound(g);
        game_begin(g, g->venue);
        break;
    case ST_OPTIONS:
        if (g->row == OPT_RESET) {
            if (!g->confirm) { g->confirm = 1; sfx(g, SFX_BACK); break; }
            reset_career(g); g->confirm = 0; g->venue = 0; g->dirty = 1; say(g, 3); select_sound(g);
        } else change(g, g->row);
        break;
    case ST_HELP: if (g->page < HELP_PAGES - 1) { g->page++; sfx(g, SFX_TICK); } else game_return(g); break;
    case ST_STATS: game_return(g); break;
    case ST_PAUSE:
        if (g->row == PAUSE_RESUME) { select_sound(g); go(g, ST_PLAY); }
        else if (g->row == PAUSE_VIEW) change(g, OPT_VIEW);
        else if (g->row == PAUSE_SPEED) change(g, OPT_SPEED);
        else if (g->row == PAUSE_HINTS) change(g, OPT_HINTS);
        else if (g->row == PAUSE_MENU) { select_sound(g); g->dirty = 1; g->menu = 0; go(g, ST_TITLE); }
        else { select_sound(g); g->row = 0; go(g, ST_LEAVE); }
        break;
    case ST_LEAVE:
        if (g->row) { g->p.active = 0; g->menu = 0; g->dirty = 1; sfx(g, SFX_OUT); if (g->c.bank < venues[0].buyin) g->c.bank = venues[0].buyin; go(g, ST_TITLE); }
        else { g->row = PAUSE_LEAVE; go(g, ST_PAUSE); }
        break;
    case ST_RESULT: select_sound(g); go(g, ST_VENUES); break;
    case ST_PLAY:
        if (g->p.ph == PH_YOU) choose(g);
        else if (g->p.ph == PH_SIZE) act(g, ACT_RAISE, g->p.bet_to);
        else if (g->p.ph == PH_AWARD || g->p.ph == PH_END) { if (g->p.t > 4) g->p.t = g->p.dur; }
        else { g->p.skip = 1; g->p.t = g->p.dur; }        /* straight to your turn, or the end of the hand */
        break;
    }
}
void game_return(struct game *g) {
    g->redraw = 1;
    switch (g->state) {
    case ST_TITLE: go(g, ST_EXIT); return;
    case ST_VENUES: if (g->confirm) { g->confirm = 0; break; } go(g, ST_TITLE); break;
    case ST_STATS: case ST_HELP: case ST_OPTIONS: go(g, ST_TITLE); break;
    case ST_PAUSE: go(g, ST_PLAY); break;
    case ST_LEAVE: g->row = PAUSE_LEAVE; go(g, ST_PAUSE); break;
    case ST_RESULT: go(g, ST_VENUES); break;
    case ST_PLAY:
        if (g->p.ph == PH_SIZE) phase(g, PH_YOU, 0);
        else { g->row = 0; go(g, ST_PAUSE); }
        break;
    }
    sfx(g, SFX_BACK);
}
/* Touch is a bonus: tap a choice or a menu row. Same rows as render.c. */
void game_tap(struct game *g, int x, int y) {
    if (g->state == ST_PLAY) {
        if (g->p.ph == PH_YOU && y >= 276) {
            int c = (x - 38) / 100;
            if (c >= 0 && c <= 2 && choice_ok(g, c)) { g->p.sel = c; choose(g); }
        } else if (g->p.ph == PH_YOU || g->p.ph == PH_SIZE) {
            if (g->p.ph == PH_SIZE && y >= 262) game_centre(g);
            else if (g->p.ph == PH_YOU && y < 190) change(g, OPT_VIEW);          /* tap the table: other view */
        } else game_centre(g);
        g->redraw = 1;
    } else if (g->state == ST_TITLE) {
        int i = (y - 200) / 22;
        if (y >= 200 && game_menu_row(g, i) >= 0) { g->menu = i; game_centre(g); }
    } else if (g->state == ST_OPTIONS || g->state == ST_PAUSE) {
        int i = (y - 74) / 32;
        if (y >= 74 && i < (g->state == ST_PAUSE ? PAUSE_COUNT : OPT_COUNT)) { if (g->row != i) g->confirm = 0; g->row = i; game_centre(g); }
    } else if (g->state == ST_VENUES && (x < 60 || x >= WIDTH - 60)) game_wheel(g, x < 60 ? -1000 : 1000);
    else game_centre(g);
}
static int number(const char **p, int *out) {
    int v = 0, neg = 0, any = 0;
    while (**p == ' ') ++*p;
    if (**p == '-') { neg = 1; ++*p; }
    while (**p >= '0' && **p <= '9' && v < 100000) { v = v * 10 + (*(*p)++ - '0'); any = 1; }
    *out = neg ? -v : v;
    return any;
}
void game_input(struct game *g, const char *s) {
    int a, b;
    if (!s[0] || s[1] != ' ') return;
    const char *p = s + 2;
    if (s[0] == 'w') { if (number(&p, &a) && a >= -4000 && a <= 4000) game_wheel(g, -a); return; }   /* + is anticlockwise */
    char kind = s[2];
    if (!kind || s[3] != ' ') return;
    p = s + 4;
    if (!number(&p, &a)) return;
    if (s[0] == 'k') {
        if (a == KEY_CENTRE && kind == 'd') { wheel_hold(g); game_centre(g); wheel_hold(g); }
        else if (a == KEY_RETURN && kind == 'd') wheel_hold(g);
        else if (a == KEY_RETURN && kind == 'u') { game_return(g); wheel_hold(g); }     /* on release: holding it quits */
        else if (a == KEY_PLAY && kind == 'u' && !g->sound_given && g->c.sound == SOUND_GAME) { g->c.sound = SOUND_MUSIC; g->dirty = 1; say(g, 4); }
    } else if (s[0] == 't' && kind == 'u' && number(&p, &b)) game_tap(g, a, b);
}

/* ---- saves ---- */
static u32 fnv(const void *v, unsigned n) { const u8 *p = v; u32 h = 2166136261u; while (n--) { h ^= *p++; h *= 16777619u; } return h; }
static void copy(void *d, const void *s, unsigned n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; }
enum { SAVE_MAGIC = 0x48454d31 };
void save_pack(const struct game *g, struct save *s) {
    zero(s, sizeof *s);
    s->magic = SAVE_MAGIC; s->career_size = sizeof s->c; s->play_size = sizeof s->p;
    copy(&s->c, &g->c, sizeof s->c); copy(&s->p, &g->p, sizeof s->p);
    s->seed = g->rng.s;
    s->check = fnv(s, sizeof *s - 4);
}
int save_unpack(struct game *g, const struct save *s, int bytes) {
    if (bytes != (int)sizeof *s || s->magic != SAVE_MAGIC || s->career_size != sizeof s->c || s->play_size != sizeof s->p) return 0;
    if (s->check != fnv(s, sizeof *s - 4)) return 0;
    copy(&g->c, &s->c, sizeof s->c); copy(&g->p, &s->p, sizeof s->p);
    g->rng.s ^= s->seed;                                  /* fresh luck each launch; the deck in play is saved */
    if (!g->rng.s) g->rng.s = 1;
    return 1;
}
