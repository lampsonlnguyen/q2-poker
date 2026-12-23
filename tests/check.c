#include "poker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); exit(1); } } while (0)

static int card(const char *s) {
    const char *r = "23456789TJQKA", *u = "cdhs";
    return (int)(strchr(r, s[0]) - r) * 4 + (int)(strchr(u, s[1]) - u);
}
static u32 ev(const char *s) {
    u8 c[7]; int n = 0;
    for (; *s; s += s[2] ? 3 : 2) c[n++] = (u8)card(s);
    return eval_cards(c, n);
}
/* an independent, slow five-card ranker to compare with */
static u32 slow5(const u8 *c) {
    int cnt[13] = {0}, fl = 1, r[5], n = 0;
    for (int i = 0; i < 5; i++) { cnt[c[i] >> 2]++; fl &= (c[i] & 3) == (c[0] & 3); }
    for (int k = 4; k; k--) for (int x = 12; x >= 0; x--) if (cnt[x] == k) for (int j = 0; j < k; j++) r[n++] = x;
    int c0 = cnt[r[0]], c1 = c0 < 5 ? cnt[r[c0]] : 0, st = 0;
    if (c0 == 1) { if (r[0] - r[4] == 4) st = 1; else if (r[0] == 12 && r[1] == 3) { st = 1; r[0] = 3; r[1] = 2; r[2] = 1; r[3] = 0; r[4] = 0; } }
    int cl = st && fl ? 8 : c0 == 4 ? 7 : c0 == 3 && c1 == 2 ? 6 : fl ? 5 : st ? 4 : c0 == 3 ? 3 : c0 == 2 && c1 == 2 ? 2 : c0 == 2 ? 1 : 0;
    u32 v = (u32)cl;
    for (int i = 0; i < 5; i++) v = v << 4 | (u32)r[i];
    return v;
}
static u32 slow7(const u8 *c) {
    u32 best = 0;
    for (int a = 0; a < 7; a++) for (int b = a + 1; b < 7; b++) {
        u8 h[5]; int n = 0;
        for (int i = 0; i < 7; i++) if (i != a && i != b) h[n++] = c[i];
        u32 v = slow5(h); if (v > best) best = v;
    }
    return best;
}
static void test_eval(void) {
    CHECK(eval_class(ev("As Ks Qs Js Ts 2d 3c")) == STRAIGHT_FLUSH);
    CHECK(!strcmp(hand_name(ev("As Ks Qs Js Ts 2d 3c")), "Royal Flush"));
    CHECK(eval_class(ev("As 2s 3s 4s 5s Kd Kc")) == STRAIGHT_FLUSH);
    CHECK(ev("6d 2s 3s 4s 5s Kd Kc") > ev("Ad 2s 3s 4s 5s Kd Kc"));
    CHECK(eval_class(ev("Qs Kd Ac 2s 3s 4d 9c")) == HIGH_CARD);            /* no wrap-around straight */
    CHECK(eval_class(ev("9s 9d 9c 5s 5d 5c Ah")) == FULL_HOUSE);
    CHECK(ev("Ks Kd Qc Qs 2s 2d Ac") == ev("Kc Kh Qd Qh 3s 3d Ad"));       /* three pairs: ace kicker */
    struct rng r = { 7 };
    int seen[9] = {0};
    for (int k = 0; k < 60000; k++) {
        u8 d[52];
        for (int i = 0; i < 52; i++) d[i] = (u8)i;
        for (int i = 0; i < 12; i++) { int j = i + rng_below(&r, 52 - i); u8 x = d[i]; d[i] = d[j]; d[j] = x; }
        u8 b[7]; memcpy(b, d, 5); b[5] = d[7]; b[6] = d[8];                /* same board, two hands */
        u32 a = eval_cards(d, 7), c = eval_cards(b, 7), sa = slow7(d), sc = slow7(b);
        CHECK(eval_class(a) == (int)(sa >> 20));
        CHECK((a > c) == (sa > sc) && (a == c) == (sa == sc));
        seen[eval_class(a)]++;
    }
    CHECK(seen[0] && seen[1] && seen[2] && seen[3] && seen[4] && seen[5] && seen[6]);
}
static void setup(struct table *t, int n, const int *stack) {
    memset(t, 0, sizeof *t);
    for (int i = 0; i < SEATS; i++) { t->seat[i].who = i < n ? (u8)i : NOBODY; t->seat[i].stack = i < n ? stack[i] : 0; }
    t->button = SEATS - 1;                       /* the next button is seat 0 */
}
static void give(struct table *t, int s, const char *a, const char *b) { t->seat[s].hole[0] = (u8)card(a); t->seat[s].hole[1] = (u8)card(b); }
static void board(struct table *t, const char *s) { for (int i = 0; i < 5; i++) t->board[i] = (u8)card(s + 3 * i); t->nboard = 5; }
static void test_rules(void) {
    struct table t; struct rng r = { 3 }; struct award a[MAX_AWARDS];
    /* heads up: the button posts the small blind and acts first, then last */
    setup(&t, 2, (int[]){ 1000, 1000 });
    hand_start(&t, &r, 10, 20);
    CHECK(t.button == 0 && t.to_act == 0 && t.seat[0].bet == 10 && t.seat[1].bet == 20);
    hand_act(&t, ACT_CALL, 0);
    CHECK(t.next == NEXT_ACT && t.to_act == 1);                            /* the big blind's option */
    hand_act(&t, ACT_CHECK, 0);
    CHECK(t.next == NEXT_STREET); hand_street(&t);
    CHECK(t.nboard == 3 && t.to_act == 1);
    hand_act(&t, ACT_RAISE, 5);  CHECK(t.current == 20);                   /* clamped to the minimum */
    hand_act(&t, ACT_RAISE, 100); CHECK(t.current == 100 && t.min_raise == 80);
    CHECK(hand_min_to(&t, 1) == 180);
    hand_act(&t, ACT_FOLD, 0);
    CHECK(t.next == NEXT_WON && hand_finish(&t, a) == 1 && a[0].amount == 80 && t.seat[0].stack == 1040 && t.seat[1].stack == 960);
    /* a short all-in raise does not reopen the betting for those who have acted */
    setup(&t, 4, (int[]){ 1000, 1000, 1000, 250 });
    hand_start(&t, &r, 10, 20);                  /* button 0, blinds 1 and 2, first to act 3 */
    CHECK(t.to_act == 3); hand_act(&t, ACT_CALL, 0);
    hand_act(&t, ACT_RAISE, 200);                /* seat 0 */
    hand_act(&t, ACT_CALL, 0); hand_act(&t, ACT_FOLD, 0);
    CHECK(t.to_act == 3); hand_act(&t, ACT_RAISE, 250);
    CHECK(t.current == 250 && t.seat[3].allin && t.to_act == 0 && !hand_can_raise(&t, 0));
    hand_act(&t, ACT_RAISE, 900); CHECK(t.current == 250 && t.seat[0].bet == 250);   /* becomes a call */
    CHECK(t.to_act == 1); hand_act(&t, ACT_CALL, 0); CHECK(t.next == NEXT_STREET);
    /* side pots: short stack wins the main, second best the side, the uncalled part returns */
    setup(&t, 3, (int[]){ 100, 300, 1000 });
    hand_start(&t, &r, 10, 20);
    give(&t, 0, "As", "Ah"); give(&t, 1, "Ks", "Kh"); give(&t, 2, "Qs", "Qh");
    hand_act(&t, ACT_RAISE, 100); hand_act(&t, ACT_RAISE, 300); hand_act(&t, ACT_RAISE, 1000);
    CHECK(t.next == NEXT_STREET && t.seat[2].stack == 700);                /* no one left to raise: a call */
    while (t.next == NEXT_STREET) hand_street(&t);
    CHECK(t.next == NEXT_SHOWDOWN); board(&t, "2c 7d 9h Jc 3d");
    CHECK(hand_finish(&t, a) == 2 && a[0].amount == 300 && a[1].amount == 400);
    CHECK(t.seat[0].stack == 300 && t.seat[1].stack == 400 && t.seat[2].stack == 700);
    /* a split pot with an odd chip: first seat left of the button takes it */
    setup(&t, 3, (int[]){ 1000, 1000, 1000 });
    hand_start(&t, &r, 10, 25);
    hand_act(&t, ACT_CALL, 0); hand_act(&t, ACT_FOLD, 0); hand_act(&t, ACT_CHECK, 0);
    while (t.next == NEXT_STREET) { hand_street(&t); while (t.next == NEXT_ACT) hand_act(&t, ACT_CHECK, 0); }
    give(&t, 0, "As", "2h"); give(&t, 2, "Ah", "2s"); board(&t, "Kc Qd 9h Jc 3d");
    hand_finish(&t, a); CHECK(a[0].amount == 60 && a[0].n == 2 && a[0].share[0] == 30);
    /* big blind all in for less: others still call the full blind */
    setup(&t, 3, (int[]){ 1000, 1000, 5 });
    hand_start(&t, &r, 10, 20);
    CHECK(t.seat[2].allin && hand_to_call(&t, 0) == 20);
}
static void test_equity(void) {
    struct table t; struct rng r = { 11 };
    setup(&t, 2, (int[]){ 1000, 1000 }); hand_start(&t, &r, 10, 20);
    give(&t, 0, "As", "Ah"); int aa = equity(&t, 0, 1, 20000, &r, 0);
    give(&t, 0, "7s", "2h"); int bad = equity(&t, 0, 1, 20000, &r, 0);
    CHECK(aa > 840 && aa < 865 && bad > 330 && bad < 360);                 /* 85.2%, 34.6% */
    long sum = 0; int n = 0, top = 0;
    for (int i = 0; i < 52; i++) for (int j = i + 1; j < 52; j++) { u8 h[2] = { (u8)i, (u8)j }; int v = hole_strength(h); sum += v; n++; top += v >= 900; }
    printf("hole strength: mean %ld, top tenth holds %d of %d\n", sum / n, top, n);
}
/* an AI's choice must not depend on cards it cannot see */
static void test_honest(void) {
    struct rng r = { 99 };
    for (int k = 0; k < 400; k++) {
        struct table t; int st[SEATS]; for (int i = 0; i < SEATS; i++) st[i] = 1500;
        setup(&t, 5, st); hand_start(&t, &r, 10, 20);
        for (int m = 0; m < k % 12 && t.next != NEXT_WON && t.next != NEXT_SHOWDOWN; m++) { if (t.next == NEXT_STREET) hand_street(&t); else hand_act(&t, ACT_CALL, 0); }
        if (t.next != NEXT_ACT) continue;
        struct table u = t; int s = t.to_act;
        for (int i = 0; i < SEATS; i++) if (i != s) u.seat[i].hole[0] = u.seat[i].hole[1] = 0;
        memset(u.deck, 0, sizeof u.deck);
        struct rng a = r, b = r;
        struct decision x = ai_decide(&t, s, &a, 4), y = ai_decide(&u, s, &b, 4);
        CHECK(x.action == y.action && x.to == y.to && x.mood == y.mood);
        rng_next(&r);
    }
}
static void test_tourneys(int show) {
    struct rng r = { 2026 };
    int runs = 240, wins[CHARS + 1] = {0};
    long hands = 0, dealt = 0, vpip = 0, pfr = 0, shows = 0, flops = 0, bluffs = 0;
    long allins = 0, multi = 0; long pv[CHARS] = {0}, pd[CHARS] = {0};
    for (int g = 0; g < runs; g++) {
        struct tourney k; memset(&k, 0, sizeof k);
        int venue = g % VENUES;
        tourney_start(&k, venue, &r);
        int total = venues[venue].players * START_STACK, guard = 0;
        CHECK(tourney_chips(&k) == total);
        while (!k.place) {
            CHECK(guard++ < 2000);
            tourney_deal(&k, &r); hands++;
            u8 in[SEATS] = {0};
            struct table *t = &k.t;
            for (int i = 0; i < SEATS; i++) if (t->seat[i].in) { dealt++; if (t->seat[i].who < CHARS) pd[t->seat[i].who]++; }
            int moves = 0;
            while (t->next == NEXT_ACT || t->next == NEXT_STREET) {
                CHECK(moves++ < 400);
                if (t->next == NEXT_STREET) { if (!t->nboard) flops++; hand_street(t); continue; }
                int s = t->to_act, pre = !t->nboard;
                CHECK(t->seat[s].in && !t->seat[s].folded && !t->seat[s].allin && t->seat[s].stack > 0);
                struct decision d = ai_decide(t, s, &r, venue);
                if (d.action == ACT_FOLD) CHECK(hand_to_call(t, s) > 0);
                bluffs += d.mood < 0;
                if (pre && d.action == ACT_RAISE) pfr++;
                if (pre && !in[s] && (d.action == ACT_RAISE || (d.action == ACT_CALL && hand_to_call(t, s)))) { in[s] = 1; vpip++; if (t->seat[s].who < CHARS) pv[t->seat[s].who]++; }
                hand_act(t, d.action, d.to);
                for (int i = 0; i < SEATS; i++) CHECK(t->seat[i].stack >= 0 && t->seat[i].stack % CHIP == 0);
            }
            struct award a[MAX_AWARDS]; shows += t->next == NEXT_SHOWDOWN;
            { int al = 0; for (int i = 0; i < SEATS; i++) al += t->seat[i].in && !t->seat[i].folded && t->seat[i].allin; allins += al > 0; multi += al > 1; }
            int pot = table_pot(t), n = hand_finish(t, a), paid = 0;
            for (int i = 0; i < n; i++) { CHECK(a[i].n > 0); int sh = 0; for (int j = 0; j < a[i].n; j++) sh += a[i].share[j]; CHECK(sh == a[i].amount); paid += sh; }
            CHECK(paid <= pot);
            tourney_after(&k, &r);
            CHECK(tourney_chips(&k) == total);
            int at = table_players(t);
            if (!k.place) CHECK(k.left == at + k.n_away && at >= 2);
        }
        CHECK(k.place >= 1 && k.place <= venues[venue].players);
        wins[CHARS] += k.place == 1;
    }
    printf("%d tournaments, %ld hands (%ld each): vpip %ld%% pfr %ld%% flop %ld%% showdown %ld%% bluffs/hand %.2f, allin %ld%%/%ld%%, seat-0 wins %d\n", runs, hands, hands / runs,
           vpip * 100 / dealt, pfr * 100 / dealt, flops * 100 / hands, shows * 100 / hands, (double)bluffs / (double)hands, allins * 100 / hands, multi * 100 / hands, wins[CHARS]);
    if (show) for (int i = 0; i < CHARS; i++) printf("  %-8s %-7s vpip %ld%% (%ld)\n", people[i].name, style_name(i), pd[i] ? pv[i] * 100 / pd[i] : 0, pd[i]);
}
#ifdef GAME_TESTS
void game_tests(void);
#endif
int main(int argc, char **argv) {
    (void)argv;
    test_eval(); test_rules(); test_equity(); test_honest(); test_tourneys(argc > 1);
#ifdef GAME_TESTS
    game_tests();
#endif
    puts("ok"); return 0;
}
