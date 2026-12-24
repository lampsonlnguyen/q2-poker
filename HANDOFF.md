# Developer notes

## Map

```
src/poker.c      hand ranking, one hand of no-limit hold'em, the tournament
src/ai.c         the 32 people and how they decide
src/game.c       screens, input, pacing, career, saves (struct game: plain data, no pointers)
src/render.c     every screen, into a 375x320 0xffRRGGBB frame
src/platform_q2.c  Q2 entry: system calls, framebuffer, input socket, save file, audio hand-over
src/sfx_worker.c, mixer.c, wav.c, sfx_crt.c   q2-poker-sfx, the sound program (glibc + alsa-lib)
src/sfx.h        the list of effects, shared by both programs
art/             PNGs the build packs (tools/gen_assets.py); tools/people.py and scenes.py drew them
sound/           WAVs (tools/sound.py)
tests/check.c    rules and AI; tests/game.c the app through its input; tests/shots.c README pictures
```

## Good to know

- **The game is freestanding**: no libc or libgcc, so no 64-bit division and nothing that calls the library. `memcpy` and `memset` live in `platform_q2.c`.
- **Chips are multiples of 5** (`CHIP`); every stack, bet and share stays so. Tests check that chips are conserved.
- **Pacing**: `next_step()` looks at the table and picks a phase; `phase_done()` acts when its time is up. `skip` makes every step one tick until your turn.
- **Wheel**: paced like Q2 Pod's menus, a step per 1400 / sensitivity units (28 at the default 50%), twice as fine for a bet size. Half a second's rest drops a part step, and a press ignores the wheel for 0.2 s. The first release moved twice as fast and felt too sensitive on a real Q2.
- **Tells**: `ai_decide` returns a mood (strong, bluff or neither); `tell()` in game.c turns it into a face. The time they take is random and says nothing.
- **Saves** hold the whole hand, deck included. Changing `struct career` or `struct play` changes their size, and an older save is then ignored: add a migration in `save_unpack` before a release that does.
- **Name**: Poker (id `poker`). It was Texas Hold'em at first, then Q2 Poker up to 1.0.0. The owner made it a separate app because it isn't the iPod original; a version that plays from the player's own `.ipg` would be another repo. Don't bring the old names or look back.
- **Started from a store**: iPod Classic: Collection holds the sound and passes the output device (and volume) as arguments. Then `sound_given` is set, the effects start on, and nothing is asked of Q2 Pod. Its saves are then in the store's `games/poker`.
- **`card/icon.png`** is a copy of `icon.png` at the path that store reads from this repository; `make art` writes both.
- **Opacity**: the Q2 reads each pixel's top byte as alpha, so `game_render` ends by setting it. A test checks.
- **Corners**: the panel's are rounded by about 34 px. Keep anything useful away from them.
- **Faces** are stored as patches over the neutral picture: keep all seven faces of a person the same outside the face.
- The art is replaceable PNG by PNG at the same size. `make art` redraws all of it and would overwrite yours.

## Releasing

Change `VERSION` on `main` and push: CI builds, tests, tags `v<VERSION>` and publishes the zip. `1.0.1` is an official release; `1.1.0-beta.1` is a pre-release. While the number stays the same, pushes build and test but publish nothing. Change it only when the owner asks for a release. A release published by hand on GitHub gets the zip attached too.

If `struct career` or `struct play` changed since the last release, add a save migration first: the release notes promise that progress carries over.

## Checked and not checked

- Host: `make check`, also under AddressSanitizer and UndefinedBehaviorSanitizer.
- The MIPS binary was run in the q2-emulation web core on Q2 Pod's newest release: found in Games, launched, played with wheel, Centre and Return, quit by holding Return, relaunched and continued the same hand.
- **On a real Q2** the wheel was found too sensitive in 1.0.0 and slowed after it. Frame rate and how the sounds come across there are unknown. In the emulator, started from iPod Classic: Collection, the worker opened the output and played.
- The opponents' balance is tuned by simulation (`build/check v` prints how loosely each one plays), not by people.
