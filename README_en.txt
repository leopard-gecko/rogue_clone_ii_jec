Rogue Clone II JEC 001 — Windows edition
=======================================

A Japanese/English port of Tim Stoehr's Rogue 5.3 clone (Version II),
retaining the original rules as far as practical.

Target: Windows 10/11 (64-bit), Windows Terminal.
Set Windows Terminal as the default terminal application.

1. Launch
---------
Extract the ZIP and run rogueclone2.exe in the "Rogue Clone II" folder.
A direct launch requests an 80-column by 24-row window. If the terminal
rejects the request, resize it manually. Shell launches do not resize it.

2. Main controls
----------------
h j k l y u b n : move (uppercase to run)
f / F           : continuous combat
i               : inventory
E               : select language (j Japanese, e English, Esc cancel)
S               : save and exit
Q               : quit
X               : dump screen to a file
v               : version information

There is no options screen or o command.
Press Space to proceed from the skull and score screens.

3. PowerShell examples
----------------------
    .\rogueclone2.exe
    .\rogueclone2.exe rogueclone2.save
    .\rogueclone2.exe -s

The initial language follows the Windows UI language by default.

4. Setting Windows environment variables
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

5. Game files
-------------
Files are created in the working directory by default:
    rogueclone2.save    saved game
    rogueclone2.scores  scores
    rogueclone2.esave   emergency save
    rogueclone2.screen  screen dump

A normal successful restore removes the save file. Save compatibility
across OSes is not guaranteed. Back up your data before upgrading.
The same score file can be displayed in Japanese or English.
Japanese text and single emoji are supported; flags and compound emoji
are outside the supported scope.

6. A Guide to the Dungeons of Doom
----------------------------------
For gameplay, screen layout, commands, combat, items and options,
see the online guide for Rogue Clone II (Japanese):

https://leopard-gecko.github.io/jrogue/guide.html?version=clone2

Original: Tim Stoehr / Rogue Clone II
See LICENSE.txt for distribution terms.
