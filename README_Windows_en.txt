Rogue Clone II JEC 001 — Windows build guide
==========================================

Target: Windows 10/11 x64, MSYS2 UCRT64, Windows Terminal.

1. Build
--------
In the MSYS2 UCRT64 shell:
    pacman -Syu
    pacman -S --needed make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-binutils mingw-w64-ucrt-x86_64-pdcurses
Restart UCRT64 if requested by the update. In the source directory:
    make
    ./rogueclone2.exe
The top-level Makefile selects Makefile.win in UCRT64 automatically.
Alternatively use make -f Makefile.win. No ./configure is required.
Only the PDCursesMod VT backend is used. Windows objects are separate
from Unix objects. make clean removes the current build.

PROG= and PROGRAM= choose the executable name. make japanese / english
select the initial language; make original defaults to English, with
unchanged game rules. DEFAULT_LANGUAGE=0/1/2 means auto/Japanese/English.

2. Setting Windows environment variables
---------------------------------------
Use the ROGUEOPTS environment variable to specify startup options.
Separate multiple options with commas.

Temporary setting in PowerShell:
    $env:ROGUEOPTS = 'language=en,name=Hero,fruit=apple'
    .\rogueclone2.exe

Temporary setting in Command Prompt:
    set "ROGUEOPTS=language=en,name=Hero,fruit=apple"
    rogueclone2.exe

These settings apply to games launched from that shell. To clear them,
run Remove-Item Env:ROGUEOPTS in PowerShell or set "ROGUEOPTS=" in
Command Prompt.

To apply the setting to double-click launches as well:
    1. Press Win + R, enter sysdm.cpl, and press Enter.
    2. Open Advanced -> Environment Variables.
    3. Under User variables, select New (or Edit if already set).
    4. Enter ROGUEOPTS as the variable name and the options as its value.
       Example: language=en,name=Hero,fruit=apple
       Do not include quotation marks or shell commands such as set.
    5. Confirm with OK, then reopen the game and any open terminals.
       If the setting is not picked up, sign out and sign in again.

To remove the setting, delete ROGUEOPTS in the same dialog.

Available options:
    language=ja       Japanese display
    language=en       English display
    language=auto     select according to the OS language
    name=NAME         player name (up to 29 UTF-8 bytes)
    fruit=FRUIT       favorite fruit (up to 30 UTF-8 bytes)
    file=FILE         default save filename (up to 253 UTF-8 bytes)
    nojump            show intermediate steps during running
    noaskquit         skip confirmation on a quit signal
    noskull / notomb  disable the skull display (equivalent options)

The file= option specifies the default filename for saving; it does not
automatically restore a game at startup. The default fruit follows the
language; a custom fruit name is retained. Use E to switch languages
while playing.

In MSYS2 UCRT64, an option can also be set for a single launch:
    ROGUEOPTS='language=en,name=Hero' ./rogueclone2.exe

3. Game data and language
-------------------------
See README_en.txt for running and commands. Use FILEDIR=, SAVEFILE=,
SCOREFILE=, ERRORFILE=, SCREENFILE= or the individual directory settings
SAVEDIR=, SCOREDIR=, ERRORDIR=, SCREENDIR= to select game-file paths.
Create custom directories before launching. Prefer C:/Users/... for
Windows absolute paths. Default data are in the working directory.
The same score file can be displayed in either language. Save files are
not guaranteed to be portable between Windows and macOS/Linux.

4. Windows-specific behavior
----------------------------
Direct launches request an 80x24 terminal; shell launches do not resize.
Cursor rendering uses the terminal's default shape after redraw and exit.
Single emoji and Japanese input use UTF-16 console input and UTF-8 output.
Ctrl-C can interrupt continuous movement/combat; queued input or an
alternate terminal may limit this. Ctrl-Break requests an emergency save
at a safe game-processing point if the console event is received.
Emergency saves during forced terminal closure or shutdown are not assured.
The skull keeps the original top-row prompt, with a wait even after
continuous combat deaths. The Windows score screen waits for Space.
POSIX Ctrl-Z job control is not available on Windows.

5. Distribution archive
-----------------------
    pacman -S --needed zip
    make dist.win
This builds in a clean staging directory and creates
rogue_clone-ii.jec.001_win.zip with a single top-level Rogue Clone II
folder containing rogueclone2.exe, README_ja.txt, README_en.txt and
LICENSE.txt. No game files, personal paths or source files are included.
Windows Terminal is the target; no separate ConsoleHost backend is provided.

6. A Guide to the Dungeons of Doom
----------------------------------
For gameplay, screen layout, commands, combat, items and options,
see the online guide for Rogue Clone II (Japanese):

https://leopard-gecko.github.io/jrogue/guide.html?version=clone2
