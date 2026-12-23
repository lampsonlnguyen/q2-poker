#pragma once
/* Sound effects, shared by the game (which queues them) and the sound worker
 * (which plays sound/NAME.wav; swap in your own WAV of the same name). One byte
 * each on the socket. tools/sound.py makes the ones in the repo. */
#define SFX_LIST(X) \
    X(DEAL, "deal")       /* a card slides out */ \
    X(FLIP, "flip")       /* board cards turn over */ \
    X(CHECK, "check")     /* a knock on the table */ \
    X(CHIPS, "chips")     /* a call or a bet */ \
    X(RAISE, "raise")     /* a bigger stack goes in */ \
    X(ALLIN, "allin") \
    X(FOLD, "fold") \
    X(POT, "pot")         /* the pot is pushed to the winner */ \
    X(TURN, "your-turn") \
    X(TICK, "tick")       /* the wheel moves a choice */ \
    X(SELECT, "select") \
    X(BACK, "back") \
    X(WIN, "win")         /* you take a pot */ \
    X(LOSE, "lose") \
    X(OUT, "knockout")    /* someone is out of the tournament */ \
    X(TROPHY, "trophy")   /* you finish in the money */
enum sfx_id {
    SFX_NONE,
#define SFX_ENUM(id, file) SFX_##id,
    SFX_LIST(SFX_ENUM)
#undef SFX_ENUM
    SFX_COUNT
};
enum { SFX_RATE = 44100 };
extern const char *const sfx_files[SFX_COUNT];
