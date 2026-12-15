# Solitaire for Kobo

Twelve solitaire games for Kobo e-readers, made for e-ink: Klondike, Double Klondike, Yukon,
Demon (Canfield), FreeCell (and Baker's Game), Forty Thieves, Spiderette, Spider, Scorpion, Pyramid,
TriPeaks and Golf. It runs as a separate app launched from
[NickelMenu](https://pgaskin.net/NickelMenu/), so it doesn't depend on Kobo's built-in games
(which firmware 6.x removes).

Built and tested on the **Kobo Libra Colour**. Layouts are sized from the screen, so other models
should work, but they haven't been tried.

<p>
<img src="docs/images/klondike.png" width="24%" alt="Klondike">
<img src="docs/images/spider.png" width="24%" alt="Spider">
<img src="docs/images/freecell.png" width="24%" alt="FreeCell">
<img src="docs/images/tripeaks.png" width="32%" alt="TriPeaks in landscape">
</p>

## Features

- Twelve games, with the usual variations as settings: Draw 1 or Draw 3, Spider with 1, 2 or 4
  suits, Baker's Game for FreeCell, and more. Each game has a rules page under Settings.
- Tap a card, then where it should go; tap a card twice to send it to its foundation. Unlimited
  undo, and the game is saved after every move.
- E-ink friendly: only the parts of the screen that change are refreshed.
- Turns round with a tap on a button in the status line, or with the reader like Kobo's own
  screens (a setting). TriPeaks plays in landscape.
- A status line with the time and battery, and brightness on the left edge as in Kobo's books.
- The power button and sleep cover save the game and put the Kobo to sleep as usual.

## Install

1. Install [NickelMenu](https://pgaskin.net/NickelMenu/) (firmware 4.x).
2. Connect the Kobo by USB and unzip `solitaire.zip` into the root of the Kobo drive, so its
   `.adds` folder merges with the existing one. (On a Mac, hold Option while dragging in Finder and
   choose **Merge**; **Replace** would delete everything else in `.adds`.)
3. Eject. **Solitaire** appears in NickelMenu's menu.

To uninstall, delete `.adds/solitaire` and `.adds/nm/solitaire`.

## Documentation

[docs/GUIDE.md](docs/GUIDE.md) covers the rules of each game as implemented, the controls and
settings, how the app works alongside Kobo's software (the power button, tilt sensor, frontlight),
the options in `start.sh`, and the source layout.

## Building

Linux or WSL2, CMake 3.20+ and a C++17 compiler. FBInk is a git submodule
(`git submodule update --init --recursive`).

```bash
# Unit tests and the screenshot / play-test tool
cmake -B build/host -DSOLITAIRE_BACKEND=none -DBUILD_TESTS=ON && cmake --build build/host
build/host/solitaire_tests
build/host/solitaire_screens shots /tmp/shots dist/.adds/solitaire/assets

# Desktop simulator (needs SDL2)
cmake -B build/sim -DSOLITAIRE_BACKEND=sdl && cmake --build build/sim
build/sim/solitaire --width 1264 --height 1680 --dpi 300

# Kobo build, with koxtoolchain's kobo toolchain in ~/x-tools/arm-kobo-linux-gnueabihf
# (or set CROSS_TC_ROOT)
tools/build-fbink.sh
cmake -B build/kobo -DCMAKE_TOOLCHAIN_FILE=cmake/kobo-toolchain.cmake -DSOLITAIRE_BACKEND=fbink
cmake --build build/kobo
tools/package.sh build/kobo     # -> dist/solitaire.zip
```

**Releases:** the version number is in `VERSION`. Pushing a commit to `main` that changes it
makes the GitHub workflow tag that commit (`v` + the version) and publish a release with the
install zip attached.

## Licence and credits

The source code is MIT licensed ([LICENSE](LICENSE)). The Kobo binary links
[FBInk](https://github.com/NiLuJe/FBInk) (GPLv3+), so the binary as distributed is GPLv3+.
The app framework comes from Paweł Świtalski's
[kobo-minesweeper](https://github.com/PawelSwitalski/kobo-minesweeper);
[ACKNOWLEDGEMENTS.md](ACKNOWLEDGEMENTS.md) lists everything this builds on.
