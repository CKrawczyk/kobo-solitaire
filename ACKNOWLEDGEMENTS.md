# Acknowledgements

| What | Author(s) | Licence | Used for |
|---|---|---|---|
| [kobo-minesweeper](https://github.com/PawelSwitalski/kobo-minesweeper) | Paweł Świtalski | MIT | The app framework: screen drawing and refresh policy (`src/platform/`), touch input, gesture recognition, saving (`src/persist/`), widgets and theme, the launcher scripts, packaging and build setup. Adapted. |
| [FBInk](https://github.com/NiLuJe/FBInk) | NiLuJe | GPLv3+ | Drawing to the Kobo's e-ink screen. Linked into the device binary. |
| [i2c-tools](https://www.kernel.org/pub/software/utils/i2c-tools/) (libi2c) | Jean Delvare and contributors | LGPL 2.1+ | Needed by FBInk on Kobo. Linked into the device binary. |
| [koxtoolchain](https://github.com/koreader/koxtoolchain) | NiLuJe and the KOReader team | — | The Kobo cross-compiler used to build the device binary. |
| [Literata](https://github.com/googlefonts/literata) | The Literata Project Authors | SIL Open Font License 1.1, see `dist/.adds/solitaire/assets/LITERATA-LICENSE.txt` | All text and the card ranks. Regular, Bold and Italic, cut down to Latin characters. |
| [DejaVu fonts](https://dejavu-fonts.github.io/) | DejaVu authors | Bitstream Vera / public domain changes, see `dist/.adds/solitaire/assets/FONT-LICENSE.txt` | The card suit symbols, and any character Literata lacks. |
| [nlohmann/json](https://github.com/nlohmann/json) | Niels Lohmann | MIT | Saved games and settings. |
| [stb_truetype](https://github.com/nothings/stb) | Sean Barrett | Public domain / MIT | Text rendering. |
| [doctest](https://github.com/doctest/doctest) | Viktor Kirilov | MIT | Unit tests (not in the device binary). |

The solitaire rules engine, card drawing and game screens were written for this project. The Klondike
and Spiderette rules follow the standard published rules of those games; no other solitaire
program's code is included.

## Licence summary

- The **source code** of this project is MIT-licensed (see `LICENSE`), like the Minesweeper
  framework it is based on.
- The **device binary** (`.adds/solitaire/solitaire`) also contains FBInk (GPLv3+) and libi2c
  (LGPL 2.1+), so when it is shared it must be under the GPLv3 (or later), with this source code
  available alongside it. MIT code can be included in a GPLv3 program.
- The game runs as its own program and does not load into Kobo's reader software, so sharing it
  raises none of the plugin licensing questions that a Nickel mod would.
