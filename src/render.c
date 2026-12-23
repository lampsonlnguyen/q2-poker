/* Everything on screen, drawn in software into a 375x320 frame. The Q2's panel
 * corners are heavily rounded (about 34 px), so nothing useful goes there. */
#include "assets.h"
#include "game.h"

static u32 *fb;
enum { WHITE = 0xffffff, INK = 0x14161c, GOLD = 0xffd45e, DIM = 0xb9c2cc, RED = 0xff6b62, GREEN = 0x7fe3a5 };
enum { LEFT, MID, RIGHT };

/* ---- pixels ---- */
static u32 mix(u32 a, u32 b, int t) {                  /* t 0..256 */
    u32 rb = (a & 0xff00ff) + ((((b & 0xff00ff) - (a & 0xff00ff)) * (u32)t) >> 8);
    u32 gg = (a & 0x00ff00) + ((((b & 0x00ff00) - (a & 0x00ff00)) * (u32)t) >> 8);
    return (rb & 0xff00ff) | (gg & 0x00ff00);
}
static void dot(int x, int y, u32 c, int a) {
    if ((unsigned)x < WIDTH && (unsigned)y < HEIGHT && a > 0) { u32 *p = fb + y * WIDTH + x; *p = a >= 256 ? c : mix(*p, c, a); }
}
static void rect(int x, int y, int w, int h, u32 c, int a) {
    int x1 = x + w > WIDTH ? WIDTH : x + w, y1 = y + h > HEIGHT ? HEIGHT : y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (; y < y1; y++) for (int i = x; i < x1; i++) { u32 *p = fb + y * WIDTH + i; *p = mix(*p, c, a); }
}
/* coverage of a pixel centre at (dx, dy) half-pixels from the centre of a circle of radius r */
static int cover(int dx, int dy, int r) {
    int d2 = dx * dx + dy * dy, r2 = 4 * r * r;
    int c = 128 + (r2 - d2) * 32 / r;                      /* (r - d) * 256 near the edge */
    return c < 0 ? 0 : c > 256 ? 256 : c;
}
static void rrect(int x, int y, int w, int h, int r, u32 c, int a) {
    if (2 * r > h) r = h / 2;
    if (2 * r > w) r = w / 2;
    if (r < 1) { rect(x, y, w, h, c, a); return; }
    for (int j = 0; j < h; j++) {
        int cy = j < r ? 2 * (r - j) - 1 : j >= h - r ? 2 * (j - (h - r)) + 1 : 0;
        for (int i = 0; i < w; i++) {
            int cx = i < r ? 2 * (r - i) - 1 : i >= w - r ? 2 * (i - (w - r)) + 1 : 0;
            dot(x + i, y + j, c, cx && cy ? a * cover(cx, cy, r) >> 8 : a);
        }
    }
}
static void disc(int cx, int cy, int r, u32 c, int a) {
    for (int j = -r - 1; j <= r; j++) for (int i = -r - 1; i <= r; i++) dot(cx + i, cy + j, c, a * cover(2 * i + 1, 2 * j + 1, r) >> 8);
}
static void ring(int cx, int cy, int r, int w, u32 c, int a) {
    for (int j = -r - 1; j <= r; j++) for (int i = -r - 1; i <= r; i++) {
        int k = cover(2 * i + 1, 2 * j + 1, r) - cover(2 * i + 1, 2 * j + 1, r - w);
        dot(cx + i, cy + j, c, a * k >> 8);
    }
}
static void image(const struct image *m, int x, int y, int a) {
    for (int j = 0; j < m->h; j++) {
        if ((unsigned)(y + j) >= HEIGHT) continue;
        const u8 *s = m->px + j * m->w, *al = m->a ? m->a + j * m->w : 0;
        u32 *d = fb + (y + j) * WIDTH + x;
        for (int i = 0; i < m->w; i++) {
            if ((unsigned)(x + i) >= WIDTH) continue;
            int v = al ? al[i] + (al[i] >> 7) : 256;
            if (a < 256) v = v * a >> 8;
            if (v >= 256) d[i] = m->pal[s[i]]; else if (v) d[i] = mix(d[i], m->pal[s[i]], v);
        }
    }
}

/* ---- text ---- */
static int width(const struct font *f, const char *s) { int w = 0; for (; *s; s++) if ((u8)*s >= 32 && (u8)*s < 131) w += f->g[(u8)*s - 32].adv; return w; }
static int text(const struct font *f, int x, int y, const char *s, u32 c, int align) {   /* y: top of the capitals */
    x -= align == MID ? width(f, s) / 2 : align == RIGHT ? width(f, s) : 0;
    y -= f->ascent - f->cap;
    for (; *s; s++) {
        if ((u8)*s < 32 || (u8)*s >= 131) continue;
        const struct glyph *g = &f->g[(u8)*s - 32];
        const u8 *b = blob + g->at;
        for (int j = 0; j < g->h; j++) for (int i = 0; i < g->w; i++, b++) if (*b) dot(x + g->x + i, y + g->y + j, c, *b + (*b >> 7));
        x += g->adv;
    }
    return x;
}
static void shade(const struct font *f, int x, int y, const char *s, u32 c, int align) {
    int k = align == MID ? width(f, s) / 2 : align == RIGHT ? width(f, s) : 0;
    text(f, x - k + 1, y + 1, s, 0x000000, LEFT); text(f, x - k, y, s, c, LEFT);
}
/* a tiny formatter: strings are built in place */
struct str { char s[96]; int n; };
static void put(struct str *b, const char *s) { while (*s && b->n < 95) b->s[b->n++] = *s++; b->s[b->n] = 0; }
static void num(struct str *b, int v) {
    char d[16]; int n = 0, k = 0;
    if (v < 0) { put(b, "-"); v = -v; }
    do { if (k && k % 3 == 0) d[n++] = ','; d[n++] = (char)('0' + v % 10); v /= 10; k++; } while (v);
    while (n && b->n < 95) b->s[b->n++] = d[--n];
    b->s[b->n] = 0;
}
#define S(name) struct str name; name.n = 0; name.s[0] = 0
static void ordinal(struct str *b, int n) { num(b, n); put(b, n % 100 / 10 == 1 ? "th" : n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th"); }
static const char *who_name(int who) { return who == HUMAN ? "You" : people[who % CHARS].name; }
static int in_hand(const struct seat *s) { return s->in && !s->folded; }

/* ---- table pieces ---- */
static void chips(int cx, int cy, int amount, int bb) {
    static const u32 col[5] = { 0xe8edf2, 0xd8423a, 0x2f9a5c, 0x2b6fd0, 0x23242c };
    int n = amount <= bb ? 1 : amount <= 4 * bb ? 2 : amount <= 12 * bb ? 3 : amount <= 40 * bb ? 4 : 5;
    for (int i = 0; i < n; i++) {
        int y = cy - i * 3; u32 c = col[(i + n) % 5];
        disc(cx, y + 2, 7, 0x000000, 110); disc(cx, y, 7, c, 256); ring(cx, y, 7, 1, 0x101010, 130);
        ring(cx, y, 5, 1, c == 0xe8edf2 ? 0x3a6fb0 : 0xffffff, 190);
    }
}
static void amount_tag(int cx, int cy, int v, int bb) {     /* chips with the number beside them */
    S(b); num(&b, v);
    int w = width(&font_small, b.s) + 24;
    rrect(cx - w / 2, cy - 8, w, 16, 8, 0x000000, 130);
    chips(cx - w / 2 + 8, cy, v, bb);
    text(&font_small, cx - w / 2 + 19, cy - 4, b.s, WHITE, LEFT);
}
static const char *move_text(const struct seat *s, struct str *b) {
    switch (s->last) {
    case ACT_FOLD: put(b, "Fold"); break;
    case ACT_CHECK: put(b, "Check"); break;
    case ACT_CALL: put(b, "Call"); break;
    case ACT_BET: put(b, "Bet "); num(b, s->bet); break;
    case ACT_RAISE: put(b, "Raise "); num(b, s->bet); break;
    case ACT_ALLIN: put(b, "All In"); break;
    case ACT_SB: put(b, "Small Blind"); break;
    case ACT_BB: put(b, "Big Blind"); break;
    default: break;
    }
    return b->s;
}
static u32 move_colour(int last) { return last == ACT_FOLD ? DIM : last == ACT_ALLIN ? RED : last == ACT_BET || last == ACT_RAISE ? GOLD : last == ACT_CALL ? GREEN : WHITE; }
static int pot_now(const struct game *g) {                  /* bets still in front of players are not in it yet */
    int n = table_pot(&g->p.k.t);
    if (g->p.ph != PH_COLLECT && g->p.ph != PH_AWARD && g->p.ph != PH_END) for (int i = 0; i < SEATS; i++) if (g->p.k.t.seat[i].in) n -= g->p.k.t.seat[i].bet;
    return n;
}
static int street_on(const struct game *g, int i) {         /* 0..256: board card i sliding in */
    const struct table *t = &g->p.k.t;
    int first = t->nboard == 3 ? 0 : t->nboard - 1;
    if (g->p.ph != PH_BOARD || i < first) return 256;
    int each = g->p.dur > 12 ? 12 : g->p.dur, at = g->p.t * 256 / (each ? each : 1) - (i - first) * 60;
    return at < 0 ? 0 : at > 256 ? 256 : at;
}
static int in_best(const struct game *g, int card) {        /* lit up when the pot is awarded */
    const struct play *p = &g->p;
    if (p->ph != PH_AWARD || p->k.t.next != NEXT_SHOWDOWN) return 1;
    const struct award *a = &p->aw[p->aw_i];
    const struct table *t = &p->k.t;
    for (int k = 0; k < a->n; k++) {
        u8 c[7]; int n = 0;
        for (int i = 0; i < 5; i++) c[n++] = t->board[i];
        c[n++] = t->seat[a->seat[k]].hole[0]; c[n++] = t->seat[a->seat[k]].hole[1];
        for (int x = 0; x < 7; x++) {                        /* a card counts if leaving it out weakens the hand */
            if (c[x] != card) continue;
            u8 d[6]; int m = 0;
            for (int i = 0; i < 7; i++) if (i != x) d[m++] = c[i];
            if (eval_cards(d, 6) < a->value) return 1;
        }
    }
    return 0;
}
static void card(const struct image *set, int c, int x, int y, int dim) {
    const struct image *m = &set[c < 52 ? c : 52];
    image(m, x, y, 256);
    if (dim) rrect(x, y, m->w, m->h, m->w / 9, 0x000000, 120);
}
static void board(const struct game *g, const struct image *set, int x, int y, int gap) {
    const struct table *t = &g->p.k.t;
    int w = set[0].w, h = set[0].h;
    for (int i = 0; i < 5; i++) {
        int cx = x + i * (w + gap);
        if (i >= t->nboard) { rrect(cx, y, w, h, 4, 0x000000, 34); continue; }
        int s = street_on(g, i);
        if (!s) continue;
        int k = 256 - s;
        card(set, s < 128 ? 52 : t->board[i], cx + ((WIDTH / 2 - cx) * k * k >> 16), y - (70 * k * k >> 16), !in_best(g, t->board[i]));
    }
}
static int my_dealt(const struct game *g) { return g->p.ph == PH_DEAL ? g->p.t * 2 >= g->p.dur ? 2 : g->p.t * 4 >= g->p.dur : 2; }

static const char *hint(const struct game *g, struct str *b) {
    const struct table *t = &g->p.k.t;
    const struct seat *m = &t->seat[0];
    if (g->c.hints == HINT_OFF || !in_hand(m) || g->p.ph == PH_DEAL) return "";
    u8 c[7] = { m->hole[0], m->hole[1] };
    for (int i = 0; i < t->nboard; i++) c[2 + i] = t->board[i];
    static const char *const n[] = { "High Card", "Pair", "Two Pair", "Three of a Kind", "Straight", "Flush", "Full House", "Four of a Kind", "Straight Flush" };
    if (t->nboard || made_class(c, 2) == ONE_PAIR) put(b, t->nboard ? hand_name(eval_cards(c, 2 + t->nboard)) : n[ONE_PAIR]);
    else if (card_suit(c[0]) == card_suit(c[1])) put(b, "Suited");
    if (g->c.hints == HINT_ODDS && g->p.odds_key == t->nboard * 16 + table_live(t) && (g->p.ph == PH_YOU || g->p.ph == PH_SIZE)) {
        put(b, b->n ? "  " : ""); put(b, "Win "); num(b, (g->p.odds + 5) / 10); put(b, "%");
    }
    return b->s;
}

/* ---- the bar at the bottom ---- */
static void button(int x, int w, const char *s, int sel, int on) {
    if (sel) { rrect(x - 2, 280, w + 4, 32, 11, WHITE, 256); rrect(x, 282, w, 28, 9, 0x1f9a62, 256); }
    else rrect(x, 282, w, 28, 9, 0x000000, on ? 150 : 80);
    text(&font_mid, x + w / 2, 291, s, on ? WHITE : 0x7a828c, MID);
}
static void action_bar(const struct game *g) {
    const struct play *p = &g->p; const struct table *t = &p->k.t;
    if (p->ph == PH_YOU) {
        int call = hand_to_call(t, 0), can = hand_can_raise(t, 0);
        S(b);
        if (!call) put(&b, "Check"); else if (call == t->seat[0].stack) put(&b, "All In"); else { put(&b, "Call "); num(&b, call); }
        button(38, 94, "Fold", p->sel == CH_FOLD, call > 0);
        button(140, 95, b.s, p->sel == CH_CALL, 1);
        button(243, 94, !can ? "Raise" : hand_min_to(t, 0) >= hand_max_to(t, 0) ? "All In" : t->current ? "Raise" : "Bet", p->sel == CH_RAISE, can);
    } else if (p->ph == PH_SIZE) {
        int min = hand_min_to(t, 0), max = hand_max_to(t, 0), pot = table_pot(t) + hand_to_call(t, 0) + t->current;
        rrect(30, 262, 315, 50, 12, 0x0b0d12, 225);
        S(b); put(&b, p->bet_to == max ? "All In  " : t->current ? "Raise to  " : "Bet  "); num(&b, p->bet_to);
        text(&font_bold, 187, 270, b.s, p->bet_to == max ? RED : GOLD, MID);
        int x0 = 52, x1 = 323, span = max - min;
        rrect(x0, 296, x1 - x0, 5, 2, 0x4a525c, 256);
        /* share of the slider without overflowing: stacks stay under 48,000 chips */
        int at = x0 + (p->bet_to - min) * (x1 - x0) / (span ? span : 1);
        rrect(x0, 296, at - x0 + 1, 5, 2, 0x1f9a62, 256);
        if (pot > min && pot < max) rect(x0 + (pot - min) * (x1 - x0) / span, 293, 2, 11, GOLD, 200);     /* a pot-sized bet */
        disc(at, 298, 8, WHITE, 256); disc(at, 298, 5, 0x1f9a62, 256);
    } else {
        S(b);
        if (p->ph == PH_AWARD) {
            const struct award *a = &p->aw[p->aw_i];
            if (a->n > 1) { for (int i = 0; i < a->n && i < 3; i++) { if (i) put(&b, i == a->n - 1 ? " and " : ", "); put(&b, who_name(t->seat[a->seat[i]].who)); } put(&b, " split "); }
            else { put(&b, who_name(t->seat[a->seat[0]].who)); put(&b, a->seat[0] ? " wins " : " win "); }
            num(&b, a->amount);
            rrect(30, 270, 315, 42, 12, 0x0b0d12, 215);
            text(&font_bold, 187, t->next == NEXT_SHOWDOWN ? 277 : 284, b.s, GOLD, MID);
            if (t->next == NEXT_SHOWDOWN) {
                S(d); if (p->n_aw > 1) put(&d, p->aw_i ? "Side pot: " : "Main pot: ");
                put(&d, hand_name(a->value)); text(&font_small, 187, 297, d.s, WHITE, MID);
            }
        } else if (p->ph == PH_END) {
            if (p->k.n_bust) {
                put(&b, who_name(p->out_who[0]));
                if (p->k.n_bust > 1) { put(&b, " and "); if (p->k.n_bust > 2) { num(&b, p->k.n_bust - 1); put(&b, " others"); } else put(&b, who_name(p->out_who[1])); put(&b, " are out"); }
                else { put(&b, " finishes "); ordinal(&b, p->out_first); }
            } else put(&b, "New players sit down");
            S(d); num(&d, p->k.left); put(&d, " players left");
            rrect(30, 270, 315, 42, 12, 0x0b0d12, 215);
            text(&font_bold, 187, 277, b.s, WHITE, MID); text(&font_small, 187, 297, d.s, DIM, MID);
        } else {
            put(&b, "Blinds "); num(&b, t->sb); put(&b, "/"); num(&b, t->bb);
            put(&b, "  \x80  Hand "); num(&b, p->k.hand); put(&b, "  \x80  "); num(&b, p->k.left); put(&b, " left");
            rrect(60, 287, 255, 18, 9, 0x000000, 110);
            text(&font_small, 187, 292, b.s, DIM, MID);
        }
    }
}

/* ---- the view from your seat ---- */
static const struct { u32 rail, light, dark; } cloth[VENUES] = {
    { 0x7a5230, 0x3f8f63, 0x1f5a3d }, { 0x5a3424, 0x2f7f6f, 0x154a42 }, { 0xd9c8ba, 0x3a6aa5, 0x1e3c6b }, { 0xb98c3c, 0xa02a44, 0x5b1023 },
    { 0xa8743f, 0x2fa3a8, 0x14666e }, { 0x2a2150, 0x6a35b8, 0x321566 }, { 0x3a201b, 0x1f8a72, 0x0c4a3e }, { 0x2b2b36, 0x2456b8, 0x102a66 } };
static void person(int who, int face, int x, int y) {
    image(&img_person[who], x, y, 256);
    if (face > 0 && face < FACES) { const struct patch *q = &img_face[who][face]; image(&q->im, x + q->x, y + q->y, 256); }
}
static void table_edge(int v) {
    for (int x = 0; x < WIDTH; x++) {
        int d = x - WIDTH / 2, top = (156 << 8) + d * d * 256 / 1500, y0 = top >> 8;     /* 24.8 */
        for (int y = y0; y < HEIGHT; y++) {
            int k = (y << 8) - top;                             /* depth below the edge */
            u32 c; int a = 256;
            if (k < 0) a = 256 + k;
            if (k < 10 * 256) c = mix(mix(cloth[v].rail, WHITE, 70), mix(cloth[v].rail, 0, 90), (k < 0 ? 0 : k) / 10);
            else if (k < 13 * 256) c = mix(cloth[v].dark, 0, 110);
            else { int f = (k - 13 * 256) / 150; c = mix(cloth[v].light, cloth[v].dark, f > 256 ? 256 : f); }
            dot(x, y, c, a);
        }
    }
}
static int blink(const struct game *g, int s) { int k = (g->ticks + s * 37) % 113; return k < 4 || (s % 3 == 0 && k > 8 && k < 12); }
static int face_of(const struct game *g, int s) { int f = g->p.face[s]; return f == F_NEUTRAL && blink(g, s) ? F_BLINK : f; }

static void mini_seat(const struct game *g, int s) {
    const struct table *t = &g->p.k.t; const struct seat *q = &t->seat[s];
    if (q->who == NOBODY) return;
    int left = s <= 3, x = left ? 12 : WIDTH - 12 - 78, y = left ? 118 - (s - 1) * 33 : 19 + (s - 4) * 33;
    int hot = s == g->p.focus && (g->p.ph == PH_THINK || g->p.ph == PH_ACTED), out = !in_hand(q);
    if (s == 4 || s == 3) x += left ? 10 : -10;                 /* clear of the rounded corners */
    if (hot) rrect(x - 2, y - 2, 82, 32, 16, GOLD, 230);
    rrect(x, y, 78, 28, 14, 0x0b0d12, out ? 165 : 200);
    int px = left ? x + 1 : x + 51, tx = left ? x + 31 : x + 47;
    image(&img_mini[q->who], px, y + 1, out ? 130 : 256);
    if (t->button == s) { disc(left ? px + 24 : px + 2, y + 23, 6, WHITE, 256); text(&font_small, left ? px + 24 : px + 2, y + 19, "D", INK, MID); }
    S(b); if (q->stack) num(&b, q->stack); else if (q->in) put(&b, "All In");
    text(&font_small, tx, y + 5, b.s, out ? 0xa4acb6 : WHITE, left ? LEFT : RIGHT);
    S(c); if (q->bet) num(&c, q->bet); else if (q->in) move_text(q, &c);
    text(&font_small, tx, y + 16, c.s, out ? 0xa4acb6 : move_colour(q->last), left ? LEFT : RIGHT);
}
static void player_view(const struct game *g) {
    const struct play *p = &g->p; const struct table *t = &p->k.t;
    int v = p->k.venue, f = p->focus;
    image(&img_room[v], 0, 0, 256);
    const struct seat *q = f > 0 ? &t->seat[f] : 0;
    int who = p->ph == PH_END && p->k.n_bust ? p->out_who[0] : q && q->who != NOBODY ? q->who : 254;
    if (who < CHARS) person(who, p->ph == PH_END && p->k.n_bust ? F_SAD : face_of(g, f), WIDTH / 2 - 80, 4);
    table_edge(v);
    for (int s = 1; s < SEATS; s++) mini_seat(g, s);
    if (who < CHARS && p->ph != PH_END) {
        /* their cards on the felt just over the rail */
        if (in_hand(q) && p->ph != PH_DEAL) {
            if (p->shown[f]) { card(img_card_s, q->hole[0], WIDTH / 2 - 35, 132, !in_best(g, q->hole[0])); card(img_card_s, q->hole[1], WIDTH / 2 + 1, 132, !in_best(g, q->hole[1])); }
            else { image(&img_back_t, WIDTH / 2 - 17, 152, 256); image(&img_back_t, WIDTH / 2 + 1, 152, 256); }
        }
        S(b); put(&b, people[who].name);
        int w = width(&font_mid, b.s) + 8 + width(&font_small, style_name(who)) + 20;
        rrect(WIDTH / 2 - w / 2, 180, w, 18, 9, 0x000000, 140);
        int x = text(&font_mid, WIDTH / 2 - w / 2 + 10, 184, b.s, WHITE, LEFT);
        text(&font_small, x + 8, 186, style_name(who), GOLD, LEFT);
        if (q->last && !p->shown[f] && p->ph != PH_DEAL) {
            S(m); move_text(q, &m);
            int hot = p->ph == PH_ACTED, mw = width(hot ? &font_bold : &font_mid, m.s) + 24;
            if (hot) { rrect(WIDTH / 2 - mw / 2, 120, mw, 26, 13, WHITE, 245); text(&font_bold, WIDTH / 2, 127, m.s, q->last == ACT_ALLIN ? 0xc8202f : INK, MID); }
            else if (p->ph != PH_THINK) { rrect(WIDTH / 2 - mw / 2, 122, mw, 22, 11, 0x0b0d12, 200); text(&font_mid, WIDTH / 2, 128, m.s, move_colour(q->last), MID); }
        } else if (p->ph == PH_THINK) {
            rrect(WIDTH / 2 - 19, 126, 38, 16, 8, 0x0b0d12, 170);
            for (int i = 0; i < 3; i++) disc(WIDTH / 2 - 9 + i * 9, 134, 2, WHITE, (g->ticks / 6) % 3 == i ? 256 : 110);
        }
    }
    /* board and pot */
    board(g, img_card_m, 134, 207, 3);
    int pot = pot_now(g);
    if (pot && p->ph != PH_AWARD && p->ph != PH_END) amount_tag(76, 189, pot, t->bb);
    if (t->seat[0].bet && p->ph != PH_COLLECT && p->ph != PH_AWARD && p->ph != PH_END) amount_tag(290, 190, t->seat[0].bet, t->bb);
    /* your cards */
    const struct seat *m = &t->seat[0];
    int n = m->in ? my_dealt(g) : 0;
    for (int i = 0; i < n; i++) card(img_card_l, m->hole[i], 22 + i * 46, 203 - i * 2, m->folded || !in_best(g, m->hole[i]));
    if (t->button == 0) { disc(126, 194, 8, 0x000000, 90); disc(126, 193, 8, WHITE, 256); text(&font_small, 126, 189, "D", INK, MID); }
    if (p->ph != PH_SIZE && p->ph != PH_AWARD && p->ph != PH_END) {
        S(b); num(&b, m->stack);
        int w = width(&font_small, b.s) + 26;
        rrect(134, 266, w, 14, 7, 0x000000, 130); chips(142, 274, 1, 5); text(&font_small, 153, 269, b.s, WHITE, LEFT);
        S(h); text(&font_small, 346, 269, hint(g, &h), GOLD, RIGHT);
    }
}

/* ---- from above ---- */
static const short seat_at[SEATS][2] = { { 187, 250 }, { 52, 206 }, { 33, 122 }, { 88, 44 }, { 187, 33 }, { 287, 44 }, { 342, 122 }, { 323, 206 } };
static const short bet_at[SEATS][2] = { { 187, 205 }, { 112, 186 }, { 80, 133 }, { 122, 94 }, { 187, 97 }, { 252, 94 }, { 296, 133 }, { 263, 186 } };
static const short button_at[SEATS][2] = { { 130, 232 }, { 96, 206 }, { 76, 156 }, { 130, 74 }, { 144, 66 }, { 245, 74 }, { 300, 156 }, { 279, 206 } };
static void table_view(const struct game *g) {
    const struct play *p = &g->p; const struct table *t = &p->k.t;
    image(&img_table[p->k.venue], 0, 0, 256);
    board(g, img_card_s, 97, 112, 4);
    int pot = pot_now(g);
    if (pot && p->ph != PH_AWARD && p->ph != PH_END) amount_tag(187, 169, pot, t->bb);
    for (int s = 1; s < SEATS; s++) {
        const struct seat *q = &t->seat[s];
        if (q->who == NOBODY) continue;
        int x = seat_at[s][0], y = seat_at[s][1], out = !in_hand(q) && p->ph != PH_END, hot = s == t->to_act || (p->ph == PH_ACTED && s == p->focus), win = 0;
        if (p->ph == PH_AWARD) for (int i = 0; i < p->aw[p->aw_i].n; i++) win |= p->aw[p->aw_i].seat[i] == s;
        if (hot || win) disc(x, y, 23, GOLD, 256);
        disc(x, y, 21, 0x0b0d12, 200);
        image(&img_thumb[q->who], x - 20, y - 20, out ? 90 : 256);
        int cx = x + (s <= 4 ? 13 : -13 - 34), cy = y - 20;
        if (in_hand(q) && p->ph != PH_DEAL) {
            if (p->shown[s]) {
                cx = x - 34; cy = y - 33; if (cx < 2) cx = 2; if (cx > WIDTH - 71) cx = WIDTH - 71; if (cy < 6) cy = 6;
                card(img_card_s, q->hole[0], cx, cy, !in_best(g, q->hole[0])); card(img_card_s, q->hole[1], cx + 35, cy, !in_best(g, q->hole[1]));
            } else { image(&img_back_t, cx, cy + 6, 256); image(&img_back_t, cx + 9, cy + 4, 256); }
        }
        rrect(x - 31, y + 14, 62, 24, 7, 0x0b0d12, out ? 150 : 215);
        text(&font_small, x, y + 17, q->last && !p->shown[s] && p->ph != PH_DEAL && (p->ph == PH_ACTED || q->last != ACT_FOLD) && !q->bet ? (q->last == ACT_CHECK ? "Check" : q->last == ACT_ALLIN ? "All In" : people[q->who].name) : people[q->who].name, out ? 0x8a929c : win ? GOLD : WHITE, MID);
        S(b); num(&b, q->stack); text(&font_small, x, y + 28, b.s, out ? 0x7a828c : GREEN, MID);
        if (p->ph == PH_ACTED && s == p->focus) {
            S(m); move_text(q, &m); int w = width(&font_mid, m.s) + 18, bx = x < 100 ? 8 : x > 275 ? WIDTH - 8 - w : x - w / 2;
            if (bx < 22 && y < 60) bx = 22;
            rrect(bx, y - 9, w, 20, 10, WHITE, 245); text(&font_mid, bx + w / 2, y - 4, m.s, q->last == ACT_ALLIN ? 0xc8202f : INK, MID);
        }
    }
    for (int s = 0; s < SEATS; s++) {
        const struct seat *q = &t->seat[s];
        if (q->who == NOBODY) continue;
        if (t->button == s) { int x = button_at[s][0], y = button_at[s][1];
            disc(x, y + 1, 7, 0x000000, 90); disc(x, y, 7, WHITE, 256); text(&font_small, x, y - 4, "D", INK, MID); }
        if (!q->bet || p->ph == PH_AWARD || p->ph == PH_END) continue;
        int k = p->ph == PH_COLLECT ? p->t * 256 / (p->dur ? p->dur : 1) : 0;       /* bets slide into the pot */
        if (k > 256) k = 256;
        amount_tag(bet_at[s][0] + ((187 - bet_at[s][0]) * k >> 8), bet_at[s][1] + ((169 - bet_at[s][1]) * k >> 8), q->bet, t->bb);
    }
    const struct seat *m = &t->seat[0];
    int n = m->in ? my_dealt(g) : 0;
    for (int i = 0; i < n; i++) card(img_card_m, m->hole[i], 146 + i * 42, 218, m->folded || !in_best(g, m->hole[i]));
    if (p->ph != PH_SIZE && p->ph != PH_AWARD && p->ph != PH_END) {
        S(b); num(&b, m->stack); int w = width(&font_small, b.s) + 26;
        rrect(140 - w, 261, w, 16, 8, 0x0b0d12, 200); chips(149 - w, 270, 1, 5); text(&font_small, 159 - w, 265, b.s, WHITE, LEFT);
        S(h); const char *ht = hint(g, &h); w = width(&font_small, ht);
        if (w) { rrect(234, 261, w + 16, 16, 8, 0x0b0d12, 200); text(&font_small, 242, 265, ht, GOLD, LEFT); }
    }
}

/* ---- menus ---- */
static void backdrop(const char *title) {
    for (int y = 0; y < HEIGHT; y++) rect(0, y, WIDTH, 1, mix(0x0e4a36, 0x04160f, y * 256 / HEIGHT), 256);
    text(&font_big, WIDTH / 2, 28, title, WHITE, MID);
}
static void list_row(int y, const char *name, const char *value, int sel) {
    if (sel) rrect(34, y, WIDTH - 68, 28, 9, 0x1f9a62, 256); else rrect(34, y, WIDTH - 68, 28, 9, WHITE, 18);
    text(&font_mid, 48, y + 9, name, WHITE, LEFT);
    text(&font_mid, WIDTH - 48, y + 9, value, sel ? WHITE : GOLD, RIGHT);
}
static void title_screen(const struct game *g) {
    static const char *const names[] = { "Continue", "Tournaments", "Statistics", "Options", "How to Play" };
    for (int i = 0; i < 8; i++) image(&img_title[i], 0, i * 40, 256);
    for (int i = 0; game_menu_row(g, i) >= 0; i++) {
        int y = 200 + i * 22;
        if (i == g->menu) rrect(112, y, 151, 21, 10, WHITE, 256);
        text(&font_mid, WIDTH / 2, y + 6, names[game_menu_row(g, i)], i == g->menu ? 0x0a4a34 : WHITE, MID);
    }
}
static void venue_screen(const struct game *g) {
    int v = g->venue, locked = v >= g->c.unlocked, poor = g->c.bank < venues[v].buyin;
    const struct venue *q = &venues[v];
    image(&img_room[v], 0, 0, 256);
    if (locked) rect(0, 0, WIDTH, 232, 0x06080c, 170);
    for (int y = 110; y < HEIGHT; y++) rect(0, y, WIDTH, 1, 0x06080c, y > 200 ? 256 : (y - 110) * 256 / 90);
    S(b); put(&b, "$"); num(&b, g->c.bank);
    int w = width(&font_mid, b.s) + 20;
    rrect(WIDTH / 2 - w / 2, 10, w, 20, 10, 0x000000, 170); text(&font_mid, WIDTH / 2, 15, b.s, GREEN, MID);
    if (locked) {
        rrect(172, 84, 31, 25, 5, GOLD, 256); ring(187, 82, 11, 4, GOLD, 256); rrect(172, 84, 31, 25, 5, GOLD, 256); disc(187, 95, 3, INK, 256); rect(186, 96, 3, 7, INK, 256);
    }
    shade(&font_big, WIDTH / 2, 156, q->name, WHITE, MID);
    text(&font_mid, WIDTH / 2, 184, q->place, GOLD, MID);
    static const char *const heads[] = { "Players", "Buy-in", "First prize" };
    for (int i = 0; i < 3; i++) {
        S(d); if (i) put(&d, "$"); num(&d, i == 0 ? q->players : i == 1 ? q->buyin : q->prize[0]);
        rrect(32 + i * 106, 204, 99, 40, 9, WHITE, 24);
        text(&font_small, 81 + i * 106, 211, heads[i], DIM, MID); text(&font_bold, 81 + i * 106, 225, d.s, i == 1 && poor && !locked ? RED : WHITE, MID);
    }
    S(m); u32 c = WHITE;
    if (g->confirm) { put(&m, "End the tournament in progress? Press again"); c = RED; }
    else if (locked) { put(&m, "Win "); put(&m, venues[g->c.unlocked - 1].name); put(&m, " to open the next venue"); c = DIM; }
    else if (poor) { put(&m, "Not enough in the bank: win more elsewhere"); c = RED; }
    else if (g->c.best_place[v]) { put(&m, "Best finish: "); ordinal(&m, g->c.best_place[v]); c = g->c.best_place[v] == 1 ? GOLD : WHITE; }
    else put(&m, "Press Centre to sit down");
    text(&font_mid, WIDTH / 2, 258, m.s, c, MID);
    for (int i = 0; i < VENUES; i++) disc(WIDTH / 2 - 49 + i * 14, 288, i == v ? 5 : 3, i == v ? WHITE : i < g->c.unlocked ? GREEN : 0x59616b, 256);
    if (v > 0) text(&font_big, 24, 74, "\x81", WHITE, LEFT);
    if (v < VENUES - 1) text(&font_big, WIDTH - 24, 74, "\x82", WHITE, RIGHT);
}
static void stat(int i, const char *name, const char *value) {
    int x = 32 + (i & 1) * 158, y = 62 + (i >> 1) * 36;
    rrect(x, y, 153, 32, 8, WHITE, 18);
    text(&font_small, x + 10, y + 6, name, DIM, LEFT); text(&font_mid, x + 10, y + 18, value, WHITE, LEFT);
}
static void stats_screen(const struct game *g) {
    const struct career *c = &g->c;
    backdrop("Statistics");
#define NUM(i, name, pre, v) do { S(b); put(&b, pre); num(&b, v); stat(i, name, b.s); } while (0)
    NUM(0, "Bank", "$", c->bank); NUM(1, "Prize money", "$", c->earned);
    { S(b); num(&b, c->titles); put(&b, " of "); num(&b, c->tourneys); stat(2, "Tournaments won", b.s); }
    NUM(3, "In the money", "", c->cashes);
    { S(b); num(&b, c->won); put(&b, " of "); num(&b, c->hands); stat(4, "Hands won", b.s); }
    { S(b); num(&b, c->showdowns_won); put(&b, " of "); num(&b, c->showdowns); stat(5, "Showdowns won", b.s); }
    NUM(6, "Biggest win", "", c->big_win); NUM(7, "Biggest loss", "", c->big_loss);
    NUM(8, "Longest streak", "", c->best_streak);
    { S(b); if (c->hands) { num(&b, c->folded * 100 / c->hands); put(&b, "%"); } else put(&b, "-"); stat(9, "Hands folded", b.s); }
    text(&font_small, 48, 262, "Best hand", DIM, LEFT);
    if (c->best_hand) {
        text(&font_mid, 48, 276, hand_name(c->best_hand), GOLD, LEFT);
        int n = 0, x = 176;                                    /* the five that make it */
        for (int i = 0; i < 7 && n < 5; i++) {
            u8 d[6]; int m = 0;
            for (int k = 0; k < 7; k++) if (k != i) d[m++] = c->best_cards[k];
            int spare = eval_cards(d, 6) >= c->best_hand, left = 7 - i;
            if (!spare || left <= 5 - n) { image(&img_card_s[c->best_cards[i]], x, 250, 256); x += 29; n++; }
        }
    } else text(&font_mid, 48, 276, "None yet", WHITE, LEFT);
}
static void options_screen(const struct game *g) {
    static const char *const names[] = { "View", "Opponent speed", "Hints", "Sound", "Reset career" };
    static const char *const hints[] = { "Off", "Hand", "Hand + odds" };
    const char *val[] = { g->c.view ? "Table" : "Player", speed_name(g->c.speed), hints[g->c.hints % 3],
                          !game_wants_sound(g) ? g->sound_given ? "Off" : "Your music" : g->audio_status == AUDIO_UNAVAILABLE || g->audio_status == AUDIO_FAILED ? "Unavailable" : "Game sounds", g->confirm ? "Press again" : "" };
    backdrop("Options");
    for (int i = 0; i < OPT_COUNT; i++) list_row(74 + i * 32, names[i], val[i], g->row == i);
    static const char *const about[] = { "Player: face to face. Table: everyone from above.", "How long the others take over their turns.",
        "What you hold, and your chance to win.", "Game sounds pause your music while they are on.", "Bank, venues and statistics start again." };
    text(&font_small, WIDTH / 2, 250, g->row == OPT_SOUND && g->sound_given ? "Cards, chips and wins." : about[g->row], DIM, MID);
    if (g->save_failed) text(&font_small, WIDTH / 2, 272, "Could not save to the card", RED, MID);
}
static void pause_screen(const struct game *g) {
    static const char *const names[] = { "Resume", "View", "Opponent speed", "Hints", "Save and go to menu", "Leave tournament" };
    static const char *const hints[] = { "Off", "Hand", "Hand + odds" };
    const char *val[] = { "", g->c.view ? "Table" : "Player", speed_name(g->c.speed), hints[g->c.hints % 3], "", "" };
    backdrop(venues[g->p.k.venue].name);
    for (int i = 0; i < PAUSE_COUNT; i++) list_row(74 + i * 32, names[i], val[i], g->row == i);
    S(b); num(&b, g->p.k.left); put(&b, " of "); num(&b, venues[g->p.k.venue].players); put(&b, " players left  \x80  Blinds "); num(&b, g->p.k.t.sb); put(&b, "/"); num(&b, g->p.k.t.bb);
    text(&font_small, WIDTH / 2, 278, b.s, DIM, MID);
}
static void leave_screen(const struct game *g) {
    backdrop("Leave?");
    text(&font_mid, WIDTH / 2, 90, "Your chips and the buy-in are gone.", WHITE, MID);
    text(&font_mid, WIDTH / 2, 112, "To keep your place, save and go to the menu.", DIM, MID);
    list_row(150, "Stay", "", !g->row); list_row(184, "Leave tournament", "", g->row);
}
static void help_screen(const struct game *g) {
    static const char *const head[HELP_PAGES] = { "The Hand", "The Betting", "Controls", "The Players", "Hand Ranks" };
    static const char *const body[HELP_PAGES][9] = {
        { "Everyone gets two cards of their own.", "Five shared cards follow: three on the", "flop, then the turn, then the river.", "", "Make the best five-card hand from all", "seven. The best hand still in at the end", "takes the pot, or everyone else folds.", 0 },
        { "Two players post the blinds to start.", "", "Fold    give up the hand", "Check   stay in when there is no bet", "Call    match the bet", "Raise   make it bigger", "", "The blinds go up every ten hands.", 0 },
        { "Wheel    pick an action, size a bet", "Centre   choose it", "Return   go back, or pause", "", "While others play, Centre skips ahead", "to your turn.", "", "Spin faster to move the bet in big steps.", 0 },
        { "Rocks wait for good cards. Loose players", "call with anything. Maniacs keep raising.", "Sharks do whatever hurts most.", "", "Watch their faces. A glance, a smirk or a", "frown means something, and it is not the", "same for everyone. Sharp players in the", "later venues hide it better.", 0 }, { 0 } };
    backdrop(head[g->page]);
    if (g->page < 4) for (int i = 0; body[g->page][i]; i++) {
        /* two or more spaces make a second column */
        const char *s = body[g->page][i]; struct str a; a.n = 0; a.s[0] = 0;
        int k = 0; while (s[k] && !(s[k] == ' ' && s[k + 1] == ' ')) { a.s[a.n++] = s[k++]; a.s[a.n] = 0; }
        while (s[k] == ' ') k++;
        text(&font_mid, 38, 70 + i * 23, a.s, s[k] ? GOLD : WHITE, LEFT);
        if (s[k]) text(&font_mid, 110, 70 + i * 23, s + k, WHITE, LEFT);
    } else {
        static const u8 ex[9][5] = { { 47, 43, 39, 35, 31 }, { 32, 33, 34, 35, 48 }, { 44, 45, 46, 20, 21 }, { 50, 38, 30, 18, 6 }, { 36, 33, 30, 27, 20 },
                                     { 40, 41, 42, 24, 3 }, { 48, 49, 28, 31, 17 }, { 38, 37, 44, 19, 8 }, { 51, 36, 30, 16, 5 } };
        static const char *const n[9] = { "Straight Flush", "Four of a Kind", "Full House", "Flush", "Straight", "Three of a Kind", "Two Pair", "Pair", "High Card" };
        static const char rk[] = "23456789TJQKA";
        for (int i = 0; i < 9; i++) {
            int y = 62 + i * 24;
            text(&font_mid, 38, y + 5, n[i], i % 2 ? WHITE : GOLD, LEFT);
            for (int k = 0; k < 5; k++) {
                int c = ex[i][k], x = 192 + k * 30; char s[3] = { rk[card_rank(c)], 0, 0 };
                if (s[0] == 'T') { s[0] = '1'; s[1] = '0'; }
                rrect(x, y, 27, 20, 4, 0xfffdf8, 256);
                u32 col = card_suit(c) == 1 || card_suit(c) == 2 ? 0xc8202f : INK;
                text(&font_small, x + 9, y + 6, s, col, MID);
                /* a suit this small is drawn directly */
                int sx = x + 20, sy = y + 10;
                if (card_suit(c) == 1) for (int j = -4; j <= 4; j++) { int hw = 4 - (j < 0 ? -j : j); rect(sx - hw * 3 / 4, sy + j, 2 * (hw * 3 / 4) + 1, 1, col, 256); }
                else if (card_suit(c) == 2) { disc(sx - 1, sy - 1, 2, col, 256); disc(sx + 2, sy - 1, 2, col, 256); for (int j = 0; j <= 4; j++) rect(sx - 4 + j, sy + j, 9 - 2 * j, 1, col, 256); }
                else if (card_suit(c) == 3) { disc(sx - 1, sy + 1, 2, col, 256); disc(sx + 2, sy + 1, 2, col, 256); for (int j = 0; j <= 4; j++) rect(sx - j, sy - 4 + j, 2 * j + 1, 1, col, 256); rect(sx, sy + 1, 1, 4, col, 256); }
                else { disc(sx + 1, sy - 2, 2, col, 256); disc(sx - 2, sy + 1, 2, col, 256); disc(sx + 3, sy + 1, 2, col, 256); rect(sx, sy - 1, 1, 6, col, 256); }
            }
        }
    }
    for (int i = 0; i < HELP_PAGES; i++) disc(WIDTH / 2 - 28 + i * 14, 296, i == g->page ? 5 : 3, i == g->page ? WHITE : 0x7a828c, 256);
}
static void result_screen(const struct game *g) {
    int v = g->p.k.venue, place = g->p.k.place, won = g->prize > 0;
    rect(0, 232, WIDTH, HEIGHT - 232, cloth[v].dark, 256); image(&img_room[v], 0, 0, 256); rect(0, 0, WIDTH, HEIGHT, 0x05070b, 185);
    if (won) for (int i = 0; i < 40; i++) {                    /* confetti */
        static const u32 col[4] = { GOLD, 0xff5e7a, 0x5ad1ff, 0x9af27a };
        int x = (i * 97 + (g->ticks * (i % 3 - 1)) / 3 + 3750) % WIDTH, y = (i * 53 + g->ticks * (2 + i % 3)) % HEIGHT;
        rect(x, y, 3 + i % 3, 3, col[i % 4], 220);
    }
    S(a); if (place == 1) put(&a, "You win!"); else { put(&a, "You finish "); ordinal(&a, place); }
    text(&font_big, WIDTH / 2, 92, a.s, place == 1 ? GOLD : WHITE, MID);
    S(b); put(&b, venues[v].name); put(&b, "  \x80  "); num(&b, venues[v].players); put(&b, " players");
    text(&font_mid, WIDTH / 2, 124, b.s, DIM, MID);
    if (won) { S(c); put(&c, "Prize  $"); num(&c, g->prize); text(&font_bold, WIDTH / 2, 156, c.s, GREEN, MID); }
    else text(&font_mid, WIDTH / 2, 156, "Out of the money this time", WHITE, MID);
    if (g->unlocked_new) { S(c); put(&c, venues[v + 1].name); put(&c, ", "); put(&c, venues[v + 1].place); put(&c, " is open"); text(&font_mid, WIDTH / 2, 186, c.s, GOLD, MID); }
    S(d); put(&d, "Bank  $"); num(&d, g->c.bank); text(&font_mid, WIDTH / 2, 216, d.s, WHITE, MID);
}
void game_render(struct game *g, u32 *px) {
    static const char *const notes[] = { "", "Still locked", "Not enough in the bank", "Career reset", "Your music is back" };
    fb = px;
    switch (g->state) {
    case ST_TITLE: case ST_EXIT: title_screen(g); break;
    case ST_VENUES: venue_screen(g); break;
    case ST_STATS: stats_screen(g); break;
    case ST_OPTIONS: options_screen(g); break;
    case ST_HELP: help_screen(g); break;
    case ST_PAUSE: pause_screen(g); break;
    case ST_LEAVE: leave_screen(g); break;
    case ST_RESULT: result_screen(g); break;
    case ST_PLAY: if (g->c.view == VIEW_TABLE) table_view(g); else player_view(g); action_bar(g); break;
    }
    if (g->note_t) { int w = width(&font_mid, notes[g->note]) + 28; rrect(WIDTH / 2 - w / 2, 40, w, 26, 13, WHITE, 245); text(&font_mid, WIDTH / 2, 48, notes[g->note], INK, MID); }
    for (int i = 0; i < WIDTH * HEIGHT; i++) px[i] |= 0xff000000u;      /* the display reads the top byte as opacity */
}
