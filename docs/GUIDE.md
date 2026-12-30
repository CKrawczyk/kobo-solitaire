# Solitaire for Kobo: guide

The full rules as implemented, the controls, and how the game works alongside Kobo's own
software. The [README](../README.md) has the short version.

## Games

**Klondike.** Draw 1 or Draw 3 (choose the default for new games in Settings), with unlimited passes
through the stock. As in Kobo's game, the Draw 3 fan shows only the cards left from the latest draw,
so you can see how many of that draw you have played. In a Draw 3 game, the **Draw 1** button switches the game to Draw 1 at any time.
This is one way: you can't switch back to Draw 3 for that game, and Undo doesn't reverse it. A win
after switching is reported as "Draw 3 then Draw 1". When every card is face up and the stock is
empty, a **Finish** button plays the rest out for you.

**Double Klondike** (two decks, 104 cards). Klondike with nine columns of 1 to 9 cards and eight
foundations, two for each suit, along the bottom (there's no room for eight in the top row). The
other 59 cards are the stock. Everything else is as in Klondike, including the draw mode setting
(shared with Klondike), the one-way switch to Draw 1, and Finish.

**Demon** (also called Canfield), laid out like Kobo's: stock and waste top left, foundations top
right, four columns under them, and the 13-card demon pile fanned down under the waste. One card is
dealt to the first foundation, and its rank starts all four; they build up by suit and wrap round
from King to Ace. The columns build down in alternating colours, also wrapping (a King on an Ace),
and any run moves as a unit. A column left empty is refilled straight away from the demon pile; once
that's used up, any card can go into an empty column. The stock deals to the waste with the same
draw setting as Klondike, with unlimited passes and the one-way switch to Draw 1. When the stock,
waste and demon pile are all empty, **Finish** plays the rest out.

**Pyramid.** 28 cards face up in a seven-row pyramid, with the stock, draw pile and the cards
taken out along the bottom. Remove cards in pairs that add up to 13 (Ace 1, Jack 11, Queen 12; a
King is 13 on its own); a card can only be used once nothing overlaps it, except that a card
covered by just one card can pair with that card (an Ace lying on a Queen). Tap a card, then its
partner; tap a King twice. The stock turns over one card at a time, and the draw pile's top card
pairs too. Three passes through the stock (the status shows which one you're on). Clearing the
pyramid wins.

**TriPeaks.** 28 cards in three overlapping peaks; only the bottom row of ten starts face up, and a
card turns over once nothing overlaps it. Tap any uncovered card that's one higher or lower than
the waste card (any suit) to move it there. King and Ace count as next to each other at first;
choose **Not next to each other** for King and Ace in Settings to stop at them. When nothing fits,
tap the stock to turn its next card onto the waste; the stock is gone through once. The number on
the stock shows how many cards are left in it. Clearing the peaks wins. TriPeaks is played in **landscape**: the
screen turns sideways while a TriPeaks game is open (either way round, following the reader), and
back to portrait for the other games.

**Golf.** 35 cards face up in seven columns of five; only the bottom card of each column can be
played. Tap a column to move its bottom card onto the waste if it's one higher or lower than the
waste card (any suit). King and Ace count as next to each other at first, as in TriPeaks; choose
**Not next to each other** for King and Ace in Settings for the traditional rule (only a Queen goes
on a King, and only a 2 on an Ace). When nothing fits, tap the stock (bottom left) to turn its next
card onto the waste; the stock's 16 cards are gone through once, and its number shows how many are
left. Clearing the columns wins.

**Spiderette** (one-deck Spider, all four suits). Laid out like Kobo's own version, so you can tell
the games apart at a glance: the columns start at the top, the four foundation slots are along the
bottom left, and the stock is bottom right. Same 7-column deal as Klondike. Build down
regardless of suit, and any descending run moves as a unit, even with mixed suits (or, with **One
suit only** in Settings, only runs all in one suit, the traditional rule). Any card or run
can go into an empty column. Tap the stock to deal one card onto every column (the number on the stock shows the deals
left). As in Spider, you can't deal while a column is empty. A complete King-to-Ace run of one suit
is removed automatically, and four of them win the game.

**Spider** (two decks, 104 cards). Played with 1, 2 or 4 suits (choose for new games in Settings;
1 suit is all Spades, 2 suits are Spades and Hearts). Ten columns: the first four get 6 cards and the
rest 5, top card face up; the other 50 make five deals of one card per column. Otherwise the same
rules and layout as Spiderette, with eight foundation slots along the bottom; eight completed runs
win. Played upright like the other games: the cards are a bit smaller to fit ten columns, which
leaves room for long columns without squeezing.

**FreeCell.** All 52 cards face up in eight columns (7 cards in the first four, 6 in the rest), with
four free cells top left and four foundations top right, as in Kobo's version. Build down in
alternating colours; any card can go into an empty column, and each free cell holds one card. A run
moves as a unit when there's room to move it one card at a time: up to (free cells + 1) × 2 for each
empty column, not counting the column it's moving to. Cards that nothing else could need any more
(Aces and 2s, then any card once both opposite-colour cards one lower are up) go to the
foundations by themselves if you choose **Automatically** in Settings (off at first: otherwise
cards go up only when you send them, for example by tapping a card twice). When every column runs
high to low, **Finish** plays the rest out.

**Baker's Game** is FreeCell built down in the same suit instead of alternating colours: choose
**By suit (Baker's Game)** under **Build down** in FreeCell's Settings. With **Automatically** on,
every card that can go up does (nothing could need it).

**Yukon.** Klondike's seven columns with no stock: every card is dealt at the start (the first
column one card; the others 1 to 6 face down under 5 face up). Build down in alternating colours,
but any face-up card can be moved, taking all the cards on top of it along, in order or not. Only
a King (with whatever is on it) goes into an empty column. Foundations top right, as in Klondike;
**Finish** appears once every card is face up and every column runs high to low.

**Scorpion.** Seven columns of seven, the first four with three cards face down; the other three
cards are the stock (bottom right), dealt one each onto the first three columns whenever you tap
it. Build down in the same suit; as in Yukon, any face-up card moves with everything on it, and
only a King goes into an empty column. A finished King-to-Ace run of one suit goes to the bottom
row, as in Spider; four of them win. Two variations in Scorpion's Settings: **Face-down cards: First three
(Scorpion II)** deals the face-down cards in the first three columns only (for new games), and
**On an empty column: Any card (Wasp)** lets any card, with whatever is on it, go into an empty
column.

**Forty Thieves.** Two decks: ten columns of four cards, all face up, and eight foundations along
the top next to the stock and waste. Build down in the same suit, one card at a time: a run moves
together only if it could be moved card by card through empty columns (two cards with one empty
column, four with two). Any card goes into an empty column. The stock is turned one card at a time
onto the waste, once only; the number on it shows how many cards are left.

## Playing

- **Tap a card** to pick it up, together with everything on top of it (outlined in black), then
  **tap where it should go**.
- **Tap the picked-up card again** to move it up to its foundation (the Ace pile). If it can't go
  there, nothing happens and the card stays picked up. (In Spiderette and Spider, completed runs go up
  on their own, so a second tap does nothing.)
- **Tap the stock** (top left in Klondike, bottom right in Spiderette and Spider) to deal. In Klondike, tapping the empty stock turns the waste over
  (marked ↻).
- **Undo** steps back one move at a time (up to 500 moves).
- **New** opens a page listing the games (Klondike, Double Klondike, Yukon, Demon, FreeCell,
  Forty Thieves, Spiderette, Spider, Scorpion, Pyramid, TriPeaks, Golf), in two columns, each with a line about it; tap one to start it. It warns you if the
  current game would be lost; **Cancel** goes back to it.
- **Exit** closes the game. It is saved after every move and reopens where you left off; with no
  saved game (the first time, or after a win), it opens a new Klondike game.

**Turning the screen** (Settings › Screen and power › **Turn the screen**):

- **Button** (the default): a half-turn arrow at the right-hand end of the status line. Tap it to
  turn the screen half a turn: portrait upside down and back, TriPeaks from one sideways position to
  the other. The tilt sensor stays off.
- **Tilting**: the game turns with the reader, like Kobo's own screens, using the reader's tilt
  sensor (Libra Colour, and other models with one): portrait either way up, and TriPeaks in
  landscape either way round. Other sideways turns are ignored. On the Libra Colour the sensor
  (kx122) is idle while Kobo's reader is paused, so the game switches it on through sysfs
  (`enable`), reads its tilt (`xyz`) four times a second while you're using the game and once a
  second after 30 seconds without a touch, and puts the switch back when it exits.
  `SOLITAIRE_GYRO=0` in `start.sh` keeps it off whatever the setting.
- **Never**: no button and no sensor.

Either way the game starts the way Kobo's reader was showing its screen. The sensor costs battery:
on the Libra Colour, a game left idle drew about 35 mA with it running and about 15 mA without
(measured with the power test below), because it interrupts the processor about 50 times a second
(and its readings about 550 more), keeping it out of its deepest idle state. Slowing its sampling
(`delay`) made no difference, so **Button** is the default.

**Screen layout:** a status line along the top, with the time (as Kobo's bar shows it, e.g.
7:34 AM) on the left, the battery on the right and, in the middle, the game, its draw mode or suits
and the number of moves (Pyramid: which pass through the stock). It updates each minute. (Kobo's own
bar can't be used: Kobo's reader is paused while the game runs.) The buttons are along the bottom:
Exit, New, Undo, Draw 1 or Finish when they apply, and Settings.

**Look:** text and card ranks are set in Literata (bundled, under the SIL Open Font License), the
suit symbols and pips in DejaVu Sans. The pages (New game, Settings, Rules) and the game's messages
share the same plain style: a serif title, thin rules, round buttons for settings.

**Frontlight:** as in Kobo's books, slide a finger up the left edge of the screen for brighter, down
for dimmer; "Brightness: 25%" shows in the middle of the status line while you slide. The game sets the light through sysfs
(`/sys/class/backlight/mxc_msp430.0/brightness` on the Libra Colour) and puts it back to Kobo's
level when it exits, so Kobo's own brightness setting still matches the light.

**Settings** (in the bottom bar) shows the settings for the game you're playing: the draw mode for new
Klondike, Double Klondike and Demon games; the number of suits for new Spider games; whether
Spider and Spiderette runs can mix suits; whether FreeCell builds by suit (Baker's Game) and sends cards to the
foundations by itself; whether King and Ace are next to each other in TriPeaks and in Golf (each its own setting); and, for every game, red suits in colour or as outlines (black and white), tap mode
(*Select, then place*, or *Move straight away*: one tap sends a card to its best place; not in
TriPeaks or Golf, where a tap always plays the card), . Two rows at the bottom open more pages:

- **Screen and power** (for every game): how often the screen does a full clearing refresh
  (after 5, 10 or 25 taps that change the screen: picking up a card, moving it, turning the stock;
  or never; the clock, battery and brightness updates on the status line don't count); how the
  screen turns (with the button, by tilting the reader, or never; see above); and how long the game may be left alone before it saves and
  gives the reader back (2, 5 or 10 minutes, or never), so the Kobo can go to sleep.
- **Rules of …** explains the rules of the game you're playing.

A new game always starts with a full refresh that flashes the screen to white first, to clear the
game list.

**Battery:** while the game runs, Kobo's own power saving is paused along with its reader, so the
game keeps its wake-ups few: it checks the power button and sleep cover (and the tilt sensor, if
it's in use) four times a second while you're playing, and once a second after 30 seconds without
a touch. Exiting when left alone (above) hands the reader back so it can sleep.

**Power test:** `SOLITAIRE_POWER_TEST=1` in `start.sh` makes a game left alone for 30 minutes log,
every 30 seconds, what wakes the processor (interrupts per second from the tilt sensor, touch panel,
timers, Wi-Fi), how much of the time it spends in its deepest idle state, and the battery's current
draw, to `power-log.csv` next to `start.sh`. It runs with the tilt sensor as usual, then sampling
slowly, then off, for `SOLITAIRE_POWER_TEST_MIN` minutes each (default 10).

While the game runs, Kobo's reader is paused. Your game is saved, and there are three ways back to
the reader:
- tap **Exit**;
- **press the power button**: the game saves and closes, and the Kobo goes to sleep as usual (works
  even if taps aren't landing where they should). Kobo's reader keeps the power button to itself,
  so the game notices the press from the button's hardware interrupt count in `/proc/interrupts`,
  and the reader then acts on the press itself once the game has closed;
- **close the sleep cover**: the same as the power button. The game reads the cover's state from
  Kobo's key device (code 59, or 35 on older models), which still works while the reader holds it;
- or leave it alone for 5 minutes (or as set in Settings › Screen and power), and the game exits
  by itself.

Kobo's reader can't see taps in the game, but its "go to sleep after" timer keeps counting. So after
a game longer than that setting, it would go to sleep the moment it resumed. To avoid that, leaving
with **Exit** after a game of a minute or more queues one press of each page-turn button (forward,
then back) for the reader to see when it resumes: nothing happens on the home screen, and in a book
they cancel out. (Not after the power button or sleep cover, which should send it to sleep, nor
after the idle exit.) `SOLITAIRE_KEEP_AWAKE=0` in `start.sh` turns this off.

## Options in start.sh

`.adds/solitaire/start.sh` sets a few options as environment variables. All are off (commented
out) unless noted:

| Option | Effect |
|---|---|
| `SOLITAIRE_DEBUG=1` | Write details (input devices, every tap, tilt sensor readings) to `crash.log` |
| `SOLITAIRE_GYRO=0` | Don't follow the tilt sensor; keep the orientation the game started in |
| `SOLITAIRE_LANDSCAPE_SWAP=1` | Turn TriPeaks' two landscape directions round (for other models) |
| `SOLITAIRE_KEEP_AWAKE=0` | Don't press the page buttons on Exit (see above) |
| `SOLITAIRE_IDLE_EXIT_SEC=N` | Exit after N seconds without a tap (0 = never); overrides the *Exit when left alone for* setting |
| `SOLITAIRE_TOUCH_SWAP_XY`, `_MIRROR_X`, `_MIRROR_Y` | Override the touch panel orientation |

## Install details

**Alternative launcher (optional):** a [KFMon](https://github.com/NiLuJe/kfmon) launcher is in
`extras/kfmon` in the source. It isn't in the package, because NickelMenu also lists every KFMon
launcher, which would add a second menu entry.

**Firmware 6.x:** NickelMenu doesn't support 6.x. Nickelite (its Qt 6 successor) can launch
separate apps and uses the same `.adds/nm` menu files, but this hasn't been tried with this game
yet.

**Uninstall:** delete `.adds/solitaire` and `.adds/nm/solitaire`.

**Touch orientation.** The touch panel is mounted rotated relative to the screen on most Kobos.
The game reads the right orientation for your model from FBInk's device data (Libra Colour: swap
the axes, then mirror Y, which matches the setting confirmed on a Libra Colour by kobo-sudoku). If
taps still land in the wrong place, the `SOLITAIRE_TOUCH_*` lines in `.adds/solitaire/start.sh`
override it. With `SOLITAIRE_DEBUG=1` in `start.sh`, `.adds/solitaire/crash.log` also records the
orientation used, every tap and the tilt sensor's readings.

**Logging.** `crash.log` starts afresh each time the game runs and normally holds only problems
(for example, if the game fails to start, it says why). `SOLITAIRE_DEBUG=1` adds the details.

## Source layout

| Path | What |
|---|---|
| `src/core/game.*` | The rules engine: all twelve games, undo, saving |
| `src/core/settings.*` | Player settings |
| `src/ui/board_view.*` | Board layout, card drawing, hit testing |
| `src/ui/screens/` | Game, New game, Settings and Rules screens |
| `src/ui/page.*`, `src/ui/icons.*`, `src/ui/widgets.*` | The shared look: status line, page header, list rows, choices, bar icons, messages |
| `src/app_shell.*`, `src/main.cpp` | Loading, saving, screen switching, main loop |
| `src/platform/`, `src/persist/` | Screen, touch and file handling (from kobo-minesweeper) |
| `tests/` | Unit tests |
| `tools/screens.cpp` | Screenshot, fuzz and touch play-test tool |
| `dist/` | Files installed on the Kobo |

