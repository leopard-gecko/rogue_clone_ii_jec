# Rogue Clone II JEC

**Rogue Clone II JEC 001**

Rogue is a computer role-playing game dating from around 1980. Explore a dungeon drawn with characters, fight monsters, use items and seek the Amulet of Yendor.

Rogue Clone II JEC is a modern Japanese/English port of Tim Stoehr's Rogue 5.3 clone (Version II) for macOS, Linux and Windows. It retains the original game's rules and command interface as far as practical.

- No interactive options screen or `o` command.
- Rooms light up upon entry and darken upon departure (except when blinded).
- Potions and scrolls are identified by use; one kind of identify scroll.
- A skull instead of the usual tombstone.
- An 80-column by 24-row character screen; switch languages with `E`.

## Build on macOS and Linux

On macOS, install Command Line Tools if necessary (`xcode-select --install`); the system ncurses library is used. On Debian/Ubuntu Linux:

```sh
sudo apt install build-essential libncurses-dev pkg-config
```

In the extracted source directory:

```sh
make
./rogue
```

To choose the executable name:

```sh
make PROG=rogueclone2
./rogueclone2
```

`PROGRAM=rogueclone2` is also accepted. `make japanese` and `make english` select the initial language. `make original` defaults to English without changing game rules.

To configure an installation:

```sh
./configure --program=rogueclone2 --prefix=/usr/local
make
make install
```

`make uninstall` removes the installed program, manual, README files and license, not your game data. Choose a writable installation prefix or use suitable permissions.

## Running and playing

Use a terminal at least 80 columns by 24 rows. With the default executable name:

| Command | Meaning |
|---|---|
| `./rogue` | Start a new game |
| `./rogue rogue.save` | Resume a saved game |
| `./rogue -s` | Display scores |

Use `h j k l y u b n` to move; uppercase movement keys run and Ctrl-direction keys run until adjacent to something. `f` fights until near death, `F` until one combatant dies, `i` shows inventory, `S` saves, `Q` quits, `X` dumps the screen and `v` shows the version. See also `man rogue` after installation or the included `rogue.6`.

## A Guide to the Dungeons of Doom

For gameplay, screen layout, commands, combat, items and options, see the [online guide for Rogue Clone II (Japanese)](https://leopard-gecko.github.io/jrogue/guide.html?version=clone2). The guide adapted for Clone II is provided on the project website.

The included historical `rogue_bsd.doc` is a reference document and describes some controls and features that differ from Clone II.

## Language and ROGUEOPTS

The initial language is automatically selected according to the OS locale. Override it through `ROGUEOPTS`, a comma-separated list:

```sh
ROGUEOPTS='language=ja,name=ローグ,fruit=りんご🍎' ./rogue
ROGUEOPTS='language=en' ./rogue
```

During play, press `E` (Shift-E), then `j` for Japanese, `e` for English or Esc to cancel. No game turn is consumed. The default fruit follows the selected language; custom fruit names are preserved.

| Option | Meaning |
|---|---|
| `language=ja/en/auto` | Japanese, English or automatic detection |
| `name=NAME` | Player name (up to 29 UTF-8 bytes) |
| `fruit=FRUIT` | Favorite fruit (up to 30 UTF-8 bytes) |
| `file=FILE` | Save filename (up to 253 UTF-8 bytes) |
| `nojump` | Show intermediate steps when running |
| `noaskquit` | Skip confirmation on the quit signal |
| `noskull` / `notomb` | Suppress the skull |

Use `./configure --default-language=auto`, `ja` or `en` to select the build default. An explicit `ROGUEOPTS` language takes precedence. Flags and compound emoji are not guaranteed to display correctly.

## Saves and scores

The default game files are `rogue.save`, `rogue.scores`, `rogue.esave` and `rogue.screen` in the working directory. Their defaults follow the program name if changed.

Use `make FILEDIR=...` or `./configure --file-dir=...` to select a common data directory. Individual `SAVEFILE`, `SCOREFILE`, `ERRORFILE`, `SCREENFILE`, `SAVEDIR`, `SCOREDIR`, `ERRORDIR` and `SCREENDIR` overrides are also supported. Configured data directories are created by `make install`, not an ordinary build. `SAVEFILE=` leaves the default save name empty.

A normal successful restore removes the saved file. Save compatibility across OSes and ABIs is not guaranteed. Scores can be displayed in either language from the same file. Recognizable legacy English reasons are translated; older executables may display internal identifiers from new scores. Back up game data before upgrading.

## Distribution archives

- `make dist.src` creates a source tar.gz without local build artifacts or game data.
- See `README_Windows_en.txt` for Windows build instructions and `make dist.win` under UCRT64 for the Windows distribution.

## Original work and license

Original Rogue Clone II by Tim Stoehr. Historical announcements, manuals and source notices are retained. See `announce.txt` for the 1986 announcement and `announce_ja.txt` for its Japanese translation. The original distribution terms include a noncommercial restriction; see `LICENSE.txt`.
