/* The computer players. They see only their own cards, the board and the
 * betting; tests/check.c proves it by swapping everyone else's cards. */
#include "poker.h"

/* name, loose, aggressive, bluff, skill, face when strong, face when bluffing */
const struct person people[CHARS] = {
    { "Walt",    20, 25,  4, 55, F_SMIRK, F_LOOK  }, { "Rosa",    45, 50, 14, 60, F_LOOK,  F_FROWN },
    { "Duke",    70, 80, 30, 45, F_FROWN, F_SMIRK }, { "Mei",     35, 65, 18, 88, F_LOOK,  F_SMIRK },
    { "Otis",    65, 25,  6, 30, F_SMIRK, F_FROWN }, { "Ingrid",  28, 60, 12, 82, F_FROWN, F_LOOK  },
    { "Sal",     50, 55, 20, 52, F_LOOK,  F_SMIRK }, { "Priya",   38, 58, 16, 78, F_SMIRK, F_LOOK  },
    { "Buck",    78, 60, 22, 25, F_SMIRK, F_FROWN }, { "Odette",  32, 48, 10, 70, F_LOOK,  F_FROWN },
    { "Kenji",   42, 72, 24, 90, F_FROWN, F_SMIRK }, { "Marge",   60, 20,  3, 28, F_SMIRK, F_LOOK  },
    { "Felix",   55, 75, 34, 58, F_LOOK,  F_FROWN }, { "Anya",    40, 70, 22, 85, F_SMIRK, F_FROWN },
    { "Gus",     25, 30,  5, 40, F_LOOK,  F_SMIRK }, { "Lola",    72, 70, 32, 48, F_SMIRK, F_LOOK  },
    { "Hank",    30, 35,  6, 50, F_FROWN, F_LOOK  }, { "Zara",    48, 78, 28, 80, F_LOOK,  F_SMIRK },
    { "Teo",     58, 45, 12, 42, F_SMIRK, F_FROWN }, { "Bea",     22, 28,  4, 62, F_FROWN, F_SMIRK },
    { "Rocco",   80, 88, 40, 38, F_LOOK,  F_FROWN }, { "Nadia",   36, 62, 15, 76, F_SMIRK, F_LOOK  },
    { "Clyde",   68, 35,  8, 22, F_FROWN, F_SMIRK }, { "June",    44, 42, 10, 56, F_LOOK,  F_FROWN },
    { "Viktor",  34, 74, 20, 92, F_FROWN, F_LOOK  }, { "Pearl",   26, 38,  7, 68, F_SMIRK, F_FROWN },
    { "Dex",     74, 82, 36, 55, F_LOOK,  F_SMIRK }, { "Simone",  40, 55, 14, 74, F_FROWN, F_LOOK  },
    { "Ravi",    52, 64, 22, 72, F_SMIRK, F_FROWN }, { "Gloria",  62, 40, 10, 35, F_LOOK,  F_SMIRK },
    { "Ace",     46, 76, 26, 95, F_FROWN, F_SMIRK }, { "Tilly",   56, 30,  6, 33, F_SMIRK, F_LOOK  },
};
const char *style_name(int who) {
    static const char *const names[STYLES] = { "Rock", "Solid", "Shark", "Loose", "Maniac" };
    const struct person *p = &people[who];
    if (p->aggro >= 78 && p->loose >= 55) return names[MANIAC];
    if (p->skill >= 78) return names[SHARK];
    if (p->loose >= 55) return names[LOOSE];
    if (p->loose <= 30) return names[ROCK];
    return names[SOLID];
}

/* Chen's points, turned into a share of the 1326 starting hands */
int hole_strength(const u8 *h) {
    static const unsigned char pts2[13] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 14, 16, 20 };   /* twice the points */
    int a = card_rank(h[0]), b = card_rank(h[1]);
    if (a < b) { int x = a; a = b; b = x; }
    int p = pts2[a];
    if (a == b) { p *= 2; if (p < 10) p = 10; }
    else {
        int gap = a - b - 1;
        if (card_suit(h[0]) == card_suit(h[1])) p += 4;
        p -= gap == 0 ? 0 : gap == 1 ? 2 : gap == 2 ? 4 : gap == 3 ? 8 : 10;
        if (gap <= 1 && a < 10) p += 2;
    }
    /* share (per mille) of the 1326 starting hands below each doubled score */
    static const short below[] = { 59, 128, 175, 222, 281, 345, 422, 493, 535, 581, 670, 753, 791, 825, 860, 894, 915, 934, 945, 956,
                                   966, 976, 977, 979, 983, 986, 986, 986, 989, 991, 991, 991, 993, 995, 995, 995, 995, 995, 995, 995, 998 };
    if (p < 0) p = 0;
    if (p > 40) p = 40;
    return below[p];
}

int equity(const struct table *t, int s, int rivals, int trials, struct rng *r, int respect) {
    u8 known[7], pool[52];
    int nk = 0, np = 0;
    known[nk++] = t->seat[s].hole[0]; known[nk++] = t->seat[s].hole[1];
    for (int i = 0; i < t->nboard; i++) known[nk++] = t->board[i];
    for (int c = 0; c < 52; c++) {
        int used = 0;
        for (int i = 0; i < nk; i++) used |= known[i] == c;
        if (!used) pool[np++] = (u8)c;
    }
    if (rivals < 1) return 1000;
    if (rivals > SEATS - 1) rivals = SEATS - 1;
    int need = 5 - t->nboard, score = 0;         /* a win is 12, a split its share of 12 */
    for (int k = 0; k < trials; k++) {
        int at = 0;
#define DRAW() do { int j = at + rng_below(r, np - at); u8 x = pool[j]; pool[j] = pool[at]; pool[at++] = x; } while (0)
        for (int i = 0; i < 2 * rivals; i += 2) {
            DRAW(); DRAW();
            /* someone who has bet or called holds better cards than a random hand */
            for (int tries = 0; tries < 3 && hole_strength(pool + at - 2) < respect; tries++) { at -= 2; DRAW(); DRAW(); }
        }
        for (int i = 0; i < need; i++) DRAW();
        u8 h[7];
        for (int i = 0; i < t->nboard; i++) h[2 + i] = t->board[i];
        for (int i = 0; i < need; i++) h[2 + t->nboard + i] = pool[2 * rivals + i];
        h[0] = known[0]; h[1] = known[1];
        u32 mine = eval_cards(h, 7);
        int split = 1, lost = 0;
        for (int i = 0; i < rivals && !lost; i++) {
            h[0] = pool[2 * i]; h[1] = pool[2 * i + 1];
            u32 v = eval_cards(h, 7);
            if (v > mine) lost = 1; else if (v == mine) split++;
        }
        if (!lost) score += 60 / split;
    }
#undef DRAW
    return score * 50 / (trials * 3);            /* 60 a win -> 1000 */
}

static int pct(struct rng *r, int p) { return rng_below(r, 100) < p; }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

struct decision ai_decide(const struct table *t, int s, struct rng *r, int venue) {
    const struct seat *me = &t->seat[s];
    const struct person *p = &people[me->who % CHARS];
    struct decision d = { ACT_CALL, 0, 0 };
    int call = hand_to_call(t, s), pot = table_pot(t), live = table_live(t), can = hand_can_raise(t, s);
    int skill = clampi(p->skill + venue * 2, 0, 100);
    int behind = 0;                              /* players still to act after me this round */
    for (int i = 1; i < SEATS; i++) {
        const struct seat *q = &t->seat[(s + i) % SEATS];
        if (q->in && !q->folded && !q->allin && !q->acted) behind++;
    }
    /* how much to respect the betting: more for raises, and only the better players do it well */
    int pressure = t->raises * 180 + (call * 3 > pot ? 120 : 0);
    int respect = clampi(pressure * skill / 100, 0, 700);
    int eq = equity(t, s, live > 5 ? 4 : live - 1, 60 + skill, r, respect);
    eq += (rng_below(r, 201) - 100) * (110 - skill) / 100;      /* weaker players misjudge */
    eq = clampi(eq, 0, 1000);
    int fair = 1000 / live, odds = call ? call * 1000 / (pot + call) : 0;
    int rel = eq * 100 / fair;                   /* 100: an average hand here */
    int effective = me->stack + me->bet, blinds = effective / t->bb;
    int to_min = hand_min_to(t, s), max = hand_max_to(t, s);

    /* short stack before the flop: all in or out */
    if (!t->nboard && blinds <= 9 && can) {
        int need = 840 - (9 - blinds) * 55 - p->loose * 3 + behind * 12 + t->raises * 90;
        int st = hole_strength(me->hole);
        if (st >= need) { d.action = ACT_RAISE; d.to = max; d.mood = st > 850 ? 1 : 0; return d; }
        if (!call) { d.action = ACT_CHECK; return d; }
        if (odds > 0 && eq > odds + 60 && call * 4 < me->stack) return d;
        if (call >= me->stack && eq > odds + 20) return d;
        d.action = ACT_FOLD;
        return d;
    }

    int bluff = p->bluff * (live <= 2 ? 3 : live == 3 ? 2 : 1) / 3;
    if (t->nboard && !t->raises && !behind) bluff += p->bluff / 2;        /* checked round to me: steal */
    int value = 160 - p->aggro / 2 - (100 - p->loose) / 12;              /* how good before betting it */
    if (live == 2) value -= 18;
    int reraise = value + 28 + t->raises * 22;
    int strong = rel >= (call ? reraise : value);
    /* the bigger the pot against the stack, the better the hand that builds it */
    int in_for = me->put * 100 / (me->put + me->stack + 1);
    if (t->nboard) {
        int floor = 540 + in_for * 5 + (call ? 150 + t->raises * 70 : 0) - p->aggro - (skill < 45 ? 40 : 0);
        if (eq < floor) strong = 0;
    }

    /* before the flop: play a share of hands set by style and seat */
    if (!t->nboard && live > 2) {
        int st = hole_strength(me->hole);
        int cut = 905 - p->loose * 6 + behind * 8 + t->raises * (170 + skill / 2 - p->loose / 2) - (call * 2 <= t->bb ? 120 : 0) - (7 - live) * 22;
        cut = clampi(cut, 60, 985);
        if (call > 8 * t->bb) cut += 70;
        if (st < cut && !(call == 0)) {
            if (can && t->raises <= 1 && behind <= 2 && pct(r, bluff / 2)) { strong = 1; d.mood = -1; }
            else { d.action = ACT_FOLD; return d; }
        }
        strong = st >= cut + (t->raises ? 90 + t->raises * 25 : 170 - p->aggro * 2);
        if (t->raises >= 2) strong = st >= 965;
        if (st < cut && d.mood == -1) strong = 1;
    }

    if (can && t->raises < 4 && strong && (d.mood == -1 || !pct(r, call ? 30 : 22))) {   /* now and then: slow-play */
        int size = 28 + rng_below(r, 30) + p->aggro / 5;                  /* percent of the pot */
        int to;
        if (!t->nboard) to = t->raises ? t->current * 5 / 2 : t->bb * (p->aggro > 70 ? 4 : 3) + (live > 5 ? t->bb / 2 : 0);
        else to = t->current + (pot + call) * size / 100;
        if (to * 5 > max * 3 && (eq > 720 || (p->aggro > 78 && eq > 560))) to = max;   /* committed anyway */
        if (to * 2 >= max && eq < 700 - p->aggro && d.mood != -1 && call) goto passive;   /* not for everything */
        d.action = ACT_RAISE; d.to = clampi(to - to % CHIP, to_min, max);
        if (!d.mood) d.mood = rel > value + 45 ? 1 : 0;
        return d;
    }
    if (can && t->raises < 2 && t->nboard && eq < fair && pct(r, call ? bluff / 3 : bluff)) {
        int to = t->current + (pot + call) * (35 + rng_below(r, 25)) / 100;
        if (to * 3 < max) {
            d.action = ACT_RAISE; d.to = clampi(to - to % CHIP, to_min, max); d.mood = -1;
            return d;
        }
    }
passive:
    if (!call) { d.action = ACT_CHECK; d.mood = rel > value + 45; return d; }
    /* calling: the price, a margin for tight players, and more care when it is for the stack */
    int margin = (50 - p->loose) + (call * 2 > me->stack ? 45 : 0) + (call * 4 > me->stack ? 20 : 0);
    margin += 30 + t->raises * 25 + (t->nboard ? call * 60 / (pot - call > 0 ? pot - call : 1) : 0);   /* bets usually mean something */
    if (call * 3 > me->stack) margin += 70;
    if (call > 5 * t->bb) margin += 35;
    if (skill < 45) margin -= 45;                                         /* calling stations */
    if (eq >= odds + margin) { d.action = ACT_CALL; d.mood = rel > value + 45; }
    else d.action = ACT_FOLD;
    return d;
}
