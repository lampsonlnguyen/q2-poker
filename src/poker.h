#pragma once
/* No-limit Texas Hold'em rules, hand ranking, the computer players and the
 * tournament around them. Pure C with no libc and no 64-bit division, so the
 * same code runs freestanding on the Q2 and in the host tests. */
typedef unsigned u32;
typedef unsigned char u8;

enum { SEATS = 8, MAX_PLAYERS = 32, CHARS = 32, HUMAN = 255, NOBODY = 254, CHIP = 5, START_STACK = 1500 };

/* cards: rank * 4 + suit, rank 0 = two .. 12 = ace, suit 0 clubs 1 diamonds 2 hearts 3 spades */
enum { NO_CARD = 255 };
static inline int card_rank(int c) { return c >> 2; }
static inline int card_suit(int c) { return c & 3; }

enum hand_class { HIGH_CARD, ONE_PAIR, TWO_PAIR, TRIPS, STRAIGHT, FLUSH, FULL_HOUSE, QUADS, STRAIGHT_FLUSH };
/* rank of the best five of n (5..7) cards: bigger wins, equal splits; class in the top bits */
u32 eval_cards(const u8 *cards, int n);
static inline int eval_class(u32 v) { return (int)(v >> 20); }
const char *hand_name(u32 v);
/* n (2..7) cards so far: the class held now, for the on-screen hint */
int made_class(const u8 *cards, int n);

struct rng { u32 s; };
u32 rng_next(struct rng *r);
static inline int rng_below(struct rng *r, int n) { return n > 0 ? (int)((rng_next(r) >> 8) % (u32)n) : 0; }

/* ---- one table, one hand ---- */
struct seat {
    u8 who;             /* character, HUMAN or NOBODY */
    u8 in, folded, allin, acted;      /* in: dealt into this hand */
    u8 hole[2];
    u8 last;            /* enum act of the latest move this street, for the label */
    int stack, bet, put; /* bet: this street; put: the whole hand */
};
enum act { ACT_NONE, ACT_FOLD, ACT_CHECK, ACT_CALL, ACT_BET, ACT_RAISE, ACT_ALLIN, ACT_SB, ACT_BB };
enum next { NEXT_ACT, NEXT_STREET, NEXT_SHOWDOWN, NEXT_WON };   /* what the hand waits for */

struct table {
    struct seat seat[SEATS];
    u8 deck[52], board[5];
    int deck_at, nboard, button, to_act, next, aggressor;
    int current, min_raise, raises, sb, bb;
};
enum { MAX_AWARDS = SEATS };
struct award { int amount, n; u8 seat[SEATS]; int share[SEATS]; u32 value; };   /* one pot */

int table_players(const struct table *t);     /* seats with a player */
int table_live(const struct table *t);        /* still in the hand */
int table_pot(const struct table *t);         /* everything put in, bets included */
void hand_start(struct table *t, struct rng *r, int sb, int bb);
int hand_to_call(const struct table *t, int s);
int hand_can_raise(const struct table *t, int s);
int hand_min_to(const struct table *t, int s);    /* smallest legal bet/raise, as a total for the street */
int hand_max_to(const struct table *t, int s);
/* ACT_FOLD, ACT_CHECK/ACT_CALL (whichever applies) or ACT_RAISE to `to`; illegal sizes are clamped */
void hand_act(struct table *t, int action, int to);
void hand_street(struct table *t);            /* NEXT_STREET: deal the next board cards */
int hand_finish(struct table *t, struct award *out);   /* NEXT_SHOWDOWN / NEXT_WON: pay; returns pots */
int hand_shown(const struct table *t, int s); /* cards go face up at the showdown */

/* ---- computer players ---- */
enum style { ROCK, SOLID, SHARK, LOOSE, MANIAC, STYLES };
enum face { F_NEUTRAL, F_BLINK, F_LOOK, F_SMIRK, F_FROWN, F_JOY, F_SAD, FACES };
struct person {
    const char *name;
    u8 loose, aggro, bluff, skill;  /* 0..100 */
    u8 tell_strong, tell_bluff;     /* the face each gives away */
};
extern const struct person people[CHARS];
const char *style_name(int who);
struct decision { int action, to, mood; };      /* mood: +1 strong, -1 bluffing, 0 neither */
struct decision ai_decide(const struct table *t, int s, struct rng *r, int venue);
/* chance in 1/1000 that seat s wins, against `rivals` hands; ties count as a share */
int equity(const struct table *t, int s, int rivals, int trials, struct rng *r, int respect);
int hole_strength(const u8 *hole);             /* 0..1000: share of starting hands it beats */

/* ---- tournaments ---- */
enum { VENUES = 8, LEVEL_HANDS = 10 };
struct venue { const char *name, *place; int players, buyin, prize[4]; };
extern const struct venue venues[VENUES];
int venue_prize(int venue, int place);          /* place 1.. ; 0 when out of the money */
struct away { u8 who; int stack; };
struct tourney {
    int venue, level, hand, left, place;        /* place: yours once it is over, else 0 */
    struct table t;
    struct away away[MAX_PLAYERS];              /* players at the other tables */
    int n_away;
    u8 bust[SEATS]; int n_bust;                 /* seats emptied by the last hand */
    u8 moved[SEATS]; int n_moved;               /* seats filled from other tables */
};
void tourney_start(struct tourney *k, int venue, struct rng *r);
void tourney_blinds(int level, int *sb, int *bb);
void tourney_deal(struct tourney *k, struct rng *r);
/* after hand_finish: bust players, play the other tables, move people here */
void tourney_after(struct tourney *k, struct rng *r);
int tourney_chips(const struct tourney *k);
