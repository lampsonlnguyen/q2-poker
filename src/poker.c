#include "poker.h"

u32 rng_next(struct rng *r) {
    u32 x = r->s ? r->s : 0x9e3779b9u;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    return r->s = x;
}

/* ---- hand ranking ---- */
static int top_bit(u32 m) { return 31 - __builtin_clz(m); }
static u32 top_bits(u32 m, int n) {              /* the n highest set bits, as 4-bit ranks */
    u32 v = 0;
    while (n--) { int b = m ? top_bit(m) : 0; v = v << 4 | (u32)b; if (m) m &= ~(1u << b); }
    return v;
}
static int straight(u32 m) {                     /* high rank of a straight, or -1 */
    u32 x = m << 1 | (m >> 12 & 1);              /* the ace also plays low, as bit 0 */
    x = x & x << 1 & x << 2 & x << 3 & x << 4;
    return x ? top_bit(x) - 1 : -1;
}
u32 eval_cards(const u8 *c, int n) {
    u32 suit[4] = {0}, one = 0, two = 0, three = 0, four = 0;
    int count[4] = {0};
    for (int i = 0; i < n; i++) {
        u32 b = 1u << (c[i] >> 2);
        suit[c[i] & 3] |= b; count[c[i] & 3]++;
        four |= three & b; three |= two & b; two |= one & b; one |= b;
    }
    int fl = -1;
    for (int i = 0; i < 4; i++) if (count[i] >= 5) fl = i;
    if (fl >= 0) {
        int s = straight(suit[fl]);
        if (s >= 0) return (u32)STRAIGHT_FLUSH << 20 | (u32)s;
    }
    if (four) {
        int q = top_bit(four);
        return (u32)QUADS << 20 | (u32)q << 4 | top_bits(one & ~(1u << q), 1);
    }
    if (three) {
        int t = top_bit(three);
        u32 rest = two & ~(1u << t);
        if (rest) return (u32)FULL_HOUSE << 20 | (u32)t << 4 | (u32)top_bit(rest);
    }
    if (fl >= 0) return (u32)FLUSH << 20 | top_bits(suit[fl], 5);
    int s = straight(one);
    if (s >= 0) return (u32)STRAIGHT << 20 | (u32)s;
    if (three) {
        int t = top_bit(three);
        return (u32)TRIPS << 20 | (u32)t << 8 | top_bits(one & ~(1u << t), 2);
    }
    if (two) {
        int p = top_bit(two);
        u32 rest = two & ~(1u << p);
        if (rest) {
            int q = top_bit(rest);
            return (u32)TWO_PAIR << 20 | (u32)p << 8 | (u32)q << 4 | top_bits(one & ~(1u << p) & ~(1u << q), 1);
        }
        return (u32)ONE_PAIR << 20 | (u32)p << 12 | top_bits(one & ~(1u << p), 3);
    }
    return top_bits(one, 5);
}
int made_class(const u8 *c, int n) {
    if (n >= 5) return eval_class(eval_cards(c, n));
    return n >= 2 && card_rank(c[0]) == card_rank(c[1]) ? ONE_PAIR : HIGH_CARD;
}
const char *hand_name(u32 v) {
    static const char *const names[] = { "High Card", "Pair", "Two Pair", "Three of a Kind", "Straight", "Flush",
                                         "Full House", "Four of a Kind", "Straight Flush" };
    if (v == ((u32)STRAIGHT_FLUSH << 20 | 12)) return "Royal Flush";
    return names[eval_class(v)];
}

/* ---- the hand ---- */
int table_players(const struct table *t) {
    int n = 0;
    for (int i = 0; i < SEATS; i++) n += t->seat[i].who != NOBODY;
    return n;
}
static int live(const struct seat *s) { return s->in && !s->folded; }
int table_live(const struct table *t) {
    int n = 0;
    for (int i = 0; i < SEATS; i++) n += live(&t->seat[i]);
    return n;
}
int table_pot(const struct table *t) {
    int n = 0;
    for (int i = 0; i < SEATS; i++) if (t->seat[i].in) n += t->seat[i].put;
    return n;
}
static int next_in(const struct table *t, int s) {
    for (int i = 1; i <= SEATS; i++) if (t->seat[(s + i) % SEATS].in) return (s + i) % SEATS;
    return s;
}
static int needs(const struct table *t, int s) {
    const struct seat *p = &t->seat[s];
    return live(p) && !p->allin && (!p->acted || p->bet < t->current);
}
static int movers(const struct table *t) {       /* players who still have chips to bet */
    int n = 0;
    for (int i = 0; i < SEATS; i++) n += live(&t->seat[i]) && !t->seat[i].allin;
    return n;
}
static void advance(struct table *t, int from) {
    if (table_live(t) == 1) { t->next = NEXT_WON; t->to_act = -1; return; }
    int n = movers(t);
    for (int i = 1; i <= SEATS; i++) {
        int s = (from + i) % SEATS;
        if (!needs(t, s)) continue;
        /* the only one left with chips, and nothing to call: no one to bet against */
        if (n == 1 && t->seat[s].bet >= t->current) continue;
        t->to_act = s; t->next = NEXT_ACT; return;
    }
    t->to_act = -1;
    t->next = t->nboard == 5 ? NEXT_SHOWDOWN : NEXT_STREET;
}
static void put_in(struct table *t, int s, int amount) {
    struct seat *p = &t->seat[s];
    if (amount >= p->stack) { amount = p->stack; p->allin = 1; }
    p->stack -= amount; p->bet += amount; p->put += amount;
}
void hand_start(struct table *t, struct rng *r, int sb, int bb) {
    for (int i = 0; i < 52; i++) t->deck[i] = (u8)i;
    for (int i = 51; i > 0; i--) { int j = rng_below(r, i + 1); u8 x = t->deck[i]; t->deck[i] = t->deck[j]; t->deck[j] = x; }
    for (int i = 0; i < 5; i++) t->board[i] = NO_CARD;
    t->deck_at = 0; t->nboard = 0; t->raises = 0; t->aggressor = -1;
    t->sb = sb; t->bb = bb; t->current = bb; t->min_raise = bb;
    int n = 0;
    for (int i = 0; i < SEATS; i++) {
        struct seat *p = &t->seat[i];
        p->in = p->who != NOBODY && p->stack > 0;
        p->folded = p->allin = p->acted = p->last = 0;
        p->bet = p->put = 0;
        p->hole[0] = p->hole[1] = NO_CARD;
        n += p->in;
    }
    t->button = next_in(t, t->button);
    for (int k = 0; k < 2; k++)
        for (int i = 0, s = t->button; i < n; i++) { s = next_in(t, s); t->seat[s].hole[k] = t->deck[t->deck_at++]; }
    int small = n == 2 ? t->button : next_in(t, t->button), big = next_in(t, small);   /* heads up the button is the small blind */
    put_in(t, small, sb); t->seat[small].last = ACT_SB;
    put_in(t, big, bb); t->seat[big].last = ACT_BB;
    advance(t, big);
}
int hand_to_call(const struct table *t, int s) {
    int need = t->current - t->seat[s].bet;
    return need < 0 ? 0 : need < t->seat[s].stack ? need : t->seat[s].stack;
}
int hand_max_to(const struct table *t, int s) { return t->seat[s].bet + t->seat[s].stack; }
int hand_can_raise(const struct table *t, int s) {
    const struct seat *p = &t->seat[s];
    return !p->acted && hand_max_to(t, s) > t->current && movers(t) > 1;   /* after a short all-in: call or fold only */
}
int hand_min_to(const struct table *t, int s) {
    int to = t->current + t->min_raise, max = hand_max_to(t, s);
    return to < max ? to : max;
}
void hand_act(struct table *t, int action, int to) {
    int s = t->to_act;
    if (t->next != NEXT_ACT || s < 0) return;
    struct seat *p = &t->seat[s];
    if (action == ACT_FOLD) {
        p->folded = 1; p->last = ACT_FOLD;
    } else if (action == ACT_RAISE && hand_can_raise(t, s)) {
        int max = hand_max_to(t, s), min = hand_min_to(t, s), was = t->current;
        to -= to % CHIP;
        if (to < min) to = min;
        if (to > max) to = max;
        put_in(t, s, to - p->bet);
        p->last = p->allin ? ACT_ALLIN : was ? ACT_RAISE : ACT_BET;
        if (to - was >= t->min_raise) {          /* a full raise opens the betting again */
            t->min_raise = to - was;
            for (int i = 0; i < SEATS; i++) if (i != s) t->seat[i].acted = 0;
        }
        t->current = to; t->raises++; t->aggressor = s;
    } else {
        int call = hand_to_call(t, s);
        put_in(t, s, call);
        p->last = p->allin && call ? ACT_ALLIN : call ? ACT_CALL : ACT_CHECK;
    }
    p->acted = 1;
    advance(t, s);
}
void hand_street(struct table *t) {
    if (t->next != NEXT_STREET) return;
    for (int i = 0; i < SEATS; i++) {
        struct seat *p = &t->seat[i];
        p->bet = 0; p->acted = 0;
        if (p->last != ACT_FOLD && p->last != ACT_ALLIN) p->last = ACT_NONE;
    }
    t->current = 0; t->min_raise = t->bb; t->raises = 0;
    t->deck_at++;                                /* burn */
    for (int n = t->nboard ? 1 : 3; n--;) t->board[t->nboard++] = t->deck[t->deck_at++];
    advance(t, t->button);
}
int hand_shown(const struct table *t, int s) { return t->next == NEXT_SHOWDOWN && live(&t->seat[s]); }

int hand_finish(struct table *t, struct award *out) {
    if (t->next != NEXT_SHOWDOWN && t->next != NEXT_WON) return 0;
    /* a bet nobody matched goes back first */
    int top = -1, first = 0, second = 0;
    for (int i = 0; i < SEATS; i++) {
        if (!t->seat[i].in) continue;
        int put = t->seat[i].put;
        if (put > first) { second = first; first = put; top = i; } else if (put > second) second = put;
    }
    if (top >= 0 && first > second) {
        t->seat[top].put = second; t->seat[top].stack += first - second;
        if (t->seat[top].bet > first - second) t->seat[top].bet -= first - second; else t->seat[top].bet = 0;
    }
    u32 value[SEATS] = {0};
    for (int i = 0; i < SEATS; i++) {
        if (!live(&t->seat[i])) continue;
        u8 c[7] = { t->seat[i].hole[0], t->seat[i].hole[1] };
        for (int k = 0; k < 5; k++) c[2 + k] = t->board[k];
        value[i] = t->next == NEXT_SHOWDOWN ? eval_cards(c, 7) : 0;
    }
    int pots = 0;
    for (int from = 0;;) {
        int level = 0;                           /* the next all-in level among those still in */
        for (int i = 0; i < SEATS; i++) {
            int put = live(&t->seat[i]) ? t->seat[i].put : 0;
            if (put > from && (!level || put < level)) level = put;
        }
        if (!level) break;
        struct award a = {0};
        for (int i = 0; i < SEATS; i++) {
            if (!t->seat[i].in) continue;
            int put = t->seat[i].put;
            a.amount += (put < level ? put : level) - (put < from ? put : from);
        }
        for (int k = 1; k <= SEATS; k++) {       /* from the button's left: odd chips go there first */
            int i = (t->button + k) % SEATS;
            if (!live(&t->seat[i]) || t->seat[i].put < level) continue;
            if (!a.n || value[i] > a.value) { a.n = 0; a.value = value[i]; }
            if (value[i] == a.value) a.seat[a.n++] = (u8)i;
        }
        int chips = a.amount / CHIP;
        for (int i = 0; i < a.n; i++) {
            a.share[i] = (chips / a.n + (i < chips % a.n)) * CHIP;
            t->seat[a.seat[i]].stack += a.share[i];
        }
        out[pots++] = a;
        from = level;
    }
    return pots;
}

/* ---- tournaments ---- */
const struct venue venues[VENUES] = {
    { "The Garage",     "California",    6,   100, {    400,    200,      0,      0 } },
    { "Corner Bar",     "Chicago",       8,   250, {   1200,    600,    200,      0 } },
    { "Riverboat",      "New Orleans",  12,   500, {   3300,   1800,    900,      0 } },
    { "Salon Rouge",    "Paris",        16,  1000, {   8000,   4500,   2500,   1000 } },
    { "Beach House",    "Aruba",        16,  2500, {  20000,  11000,   6000,   3000 } },
    { "Neon Room",      "Tokyo",        24,  5000, {  60000,  32000,  18000,  10000 } },
    { "Pearl Palace",   "Macau",        24, 10000, { 120000,  64000,  36000,  20000 } },
    { "The Main Event", "Las Vegas",    32, 25000, { 400000, 200000, 120000,  80000 } },
};
int venue_prize(int venue, int place) { return place >= 1 && place <= 4 ? venues[venue].prize[place - 1] : 0; }

void tourney_blinds(int level, int *sb, int *bb) {
    static const short small[] = { 10, 15, 25, 50, 75, 100, 150, 200, 300, 400, 600, 800, 1000, 1500, 2000, 3000, 4000, 6000 };
    int n = sizeof small / sizeof *small;
    *sb = small[level < n ? level : n - 1];
    *bb = 2 * *sb;
}
static void sit(struct tourney *k, int s, int who, int stack) {
    struct seat *p = &k->t.seat[s];
    p->who = (u8)who; p->stack = stack; p->in = p->folded = p->allin = p->last = 0; p->bet = p->put = 0;
    p->hole[0] = p->hole[1] = NO_CARD;
}
static int seats_wanted(int left) {              /* players at your table with `left` still in */
    int tables = (left + SEATS - 1) / SEATS;
    return (left + tables - 1) / tables;
}
static void fill_table(struct tourney *k, struct rng *r) {
    static const u8 order[SEATS] = { 0, 4, 2, 6, 3, 5, 1, 7 };
    int want = seats_wanted(k->left);
    for (int i = 0; i < SEATS && table_players(&k->t) < want && k->n_away; i++) {
        int s = order[i];
        if (k->t.seat[s].who != NOBODY) continue;
        int a = rng_below(r, k->n_away);
        sit(k, s, k->away[a].who, k->away[a].stack);
        k->away[a] = k->away[--k->n_away];
        k->moved[k->n_moved++] = (u8)s;
    }
}
void tourney_start(struct tourney *k, int venue, struct rng *r) {
    u8 cast[CHARS];
    for (int i = 0; i < CHARS; i++) cast[i] = (u8)i;
    for (int i = CHARS - 1; i > 0; i--) { int j = rng_below(r, i + 1); u8 x = cast[i]; cast[i] = cast[j]; cast[j] = x; }
    /* the early venues draw gentler company, the late ones sharper: sort the draw a little */
    for (int i = 1; i < CHARS; i++)
        for (int j = i; j > 0; j--) {
            int a = people[cast[j - 1]].skill, b = people[cast[j]].skill;
            if (venue < VENUES / 2 ? a <= b + 25 : a >= b - 25) break;
            u8 x = cast[j]; cast[j] = cast[j - 1]; cast[j - 1] = x;
        }
    k->venue = venue; k->level = 0; k->hand = 0; k->place = 0; k->n_bust = k->n_moved = 0;
    k->left = venues[venue].players;
    k->n_away = 0;
    for (int i = 0; i < SEATS; i++) sit(k, i, NOBODY, 0);
    sit(k, 0, HUMAN, START_STACK);
    for (int i = 0; i < k->left - 1; i++) { k->away[k->n_away].who = cast[i]; k->away[k->n_away++].stack = START_STACK; }
    fill_table(k, r);
    k->n_moved = 0;
    k->t.button = rng_below(r, SEATS);
}
void tourney_deal(struct tourney *k, struct rng *r) {
    int sb, bb;
    k->level = k->hand / LEVEL_HANDS;
    k->hand++;
    tourney_blinds(k->level, &sb, &bb);
    hand_start(&k->t, r, sb, bb);
}
int tourney_chips(const struct tourney *k) {
    int n = 0;
    for (int i = 0; i < SEATS; i++) if (k->t.seat[i].who != NOBODY) n += k->t.seat[i].stack;
    for (int i = 0; i < k->n_away; i++) n += k->away[i].stack;
    return n;
}
void tourney_after(struct tourney *k, struct rng *r) {
    k->n_bust = k->n_moved = 0;
    int out = 0, me_out = 0;
    for (int i = 0; i < SEATS; i++) {
        struct seat *p = &k->t.seat[i];
        if (p->who == NOBODY || p->stack > 0) continue;
        if (p->who == HUMAN) me_out = 1;
        else { k->bust[k->n_bust++] = (u8)i; p->who = NOBODY; p->in = 0; }
        out++;
    }
    /* busting in the same hand: more chips at the start of it would place higher; the
     * human is always given the better of the tied places */
    k->left -= out;
    if (me_out) { k->place = k->left + 1; return; }
    if (k->left == 1) { k->place = 1; return; }
    /* the other tables: about one big pot per table per hand, for a few blinds */
    int tables = (k->n_away + SEATS - 1) / SEATS;
    while (tables-- && k->n_away > 1) {
        int a = rng_below(r, k->n_away), b = rng_below(r, k->n_away - 1);
        if (b >= a) b++;
        int edge = 50 + (people[k->away[a].who].skill - people[k->away[b].who].skill) / 6;
        if (rng_below(r, 100) >= edge) { int x = a; a = b; b = x; }       /* a wins */
        int pot = k->t.bb * (2 + rng_below(r, 10));
        if (rng_below(r, 100) < 12) pot *= 8;                             /* a big one */
        if (pot > k->away[a].stack) pot = k->away[a].stack;
        if (pot > k->away[b].stack) pot = k->away[b].stack;
        k->away[a].stack += pot; k->away[b].stack -= pot;
        if (!k->away[b].stack) { k->away[b] = k->away[--k->n_away]; k->left--; }
    }
    fill_table(k, r);
}
