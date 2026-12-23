# Texas Hold'em for Q2 Pod

No-limit Texas Hold'em tournaments for the Shanling Q2 running [Q2 Pod](https://github.com/DiamondBond/q2-pod), after the 2006 iPod click wheel game: face-to-face opponents with their own styles and tells, tournaments that move from a garage to Las Vegas, and everything on the wheel. Play money only.

<p align="center">
  <img src="docs/screenshots/title.png" width="250" alt="Title">
  <img src="docs/screenshots/garage.png" width="250" alt="Your turn at The Garage">
  <img src="docs/screenshots/riverboat.png" width="250" alt="An opponent thinking on the Riverboat">
  <img src="docs/screenshots/paris.png" width="250" alt="A showdown in Paris">
  <img src="docs/screenshots/table.png" width="250" alt="The table view">
  <img src="docs/screenshots/vegas.png" width="250" alt="Sizing a bet in Las Vegas">
</p>

## Install

Download `q2-poker.zip` from the [latest release](https://github.com/lampsonlnguyen/q2-poker/releases/latest) and extract it to the root of the microSD card (it makes the hidden folder `.poker`), then open **Library → Games → Texas Hold'em**.

## Controls

| | |
|---|---|
| Wheel | Pick Fold, Check/Call or Bet/Raise; size a bet (spin faster for bigger steps); move in menus |
| Centre | Choose. While others play, skip to your turn or to the end of the hand |
| Return | Undo a bet size; pause. Hold to quit: your place is saved |
| Touch | Optional: tap a choice or a menu row; tap the scene on your turn to change the view |

Play/Pause and the side buttons stay with your music.

## The game

- **Eight venues**, 6 to 32 players. Win one to open the next. Bigger fields play at several tables, and people move to yours as seats empty.
- **32 opponents**, each with a style (Rock, Solid, Shark, Loose, Maniac), a skill level and two tells: one face for a strong hand, another for a bluff. They leak less in later venues. They only know what a player at the table would know; a test swaps every hidden card and checks that they decide the same.
- **Full no-limit rules**: heads-up blinds, minimum raises, short all-ins that don't reopen the betting, side pots, split pots with odd chips, uncalled bets returned.
- **Two views**: face to face, or the table from above.
- **Options**: opponent speed (Slow to Fastest), hints (off, your hand, your hand and chance to win), sound.
- **Saved at every turn**, so quitting or a flat battery brings you back to the same hand.

It is also a game in [iPod Classic: Collection](https://github.com/Carbon-66/q2-ipodgames), which starts it with the sound effects on.

**Sound.** By default your music keeps playing and the game is silent. *Options → Sound → Game sounds* pauses the music and plays the effects instead (Q2 Pod can't mix the two). Every effect is a WAV in `.poker/sound/`; replace any with your own of the same name.

## How it relates to the iPod game

A native remake, not an emulation. The original's program is encrypted, so the rules, opponents and tournaments here are written from scratch in C, following how the iPod game is described: location tournaments, two views, wheel controls, opponent speed, tells and statistics. The people, venues, cards and sounds are original artwork made for this repo; nothing from the `.ipg` is included.

Not here yet: the original's artwork read from your own `.ipg` (as [q2-minigolf](https://github.com/lampsonlnguyen/q2-minigolf) does), its secret tournaments, and custom player names.

## Build

```sh
make check         # host tests: rules, AI, tournaments, screens, saves, sounds
make               # dist/q2-poker.zip (clang, ld.lld, Python 3 with Pillow)
make SFX=1         # with the sound worker: needs the Q2 sysroot, see .github/workflows/build.yml
make screenshots   # docs/screenshots from real play
```

[HANDOFF.md](HANDOFF.md) has the code map and the things worth knowing before a change.
