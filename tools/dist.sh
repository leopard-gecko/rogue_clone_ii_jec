#!/bin/sh
# Stage a fixed list of files; exclude local build artifacts and game data.
set -eu
mode=${1:?src, win or win-tree}; name=${2:?archive name}
case "$name" in ''|.|..|[-.]*|*[!A-Za-z0-9_.-]*) echo 'Invalid archive name' >&2; exit 1;; esac
root=$(pwd -P)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/rogueclone2-dist.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
stage="$tmp/$name"
mkdir -p "$stage/jec" "$stage/windows/dist" "$stage/tools" "$stage/.github/workflows" "$stage/scripts" "$stage/homebrew/templates"
for f in Bugs Bugs2 Makefile Makefile.win Patch3 Patches01 Patches02 announce.txt announce_ja.txt configure manifest notes.txt patchlevel.h readme rogue.6 rogue_bsd.doc README.md README_en.md README_Windows.md README_Windows_en.md LICENSE.txt dist.mk .gitignore .gitattributes; do
    cp -p "$f" "$stage/"
done
for f in curses hit init inventory level machdep main message monster move object pack play random ring room save score spec_hit throw trap use zap; do cp -p "$f.c" "$stage/"; done
cp -p rogue.h "$stage/"
for f in language.c language.h unicode_text.c unicode_text.h; do cp -p "jec/$f" "$stage/jec/"; done
for f in machdep_win.c rogue_windows.h unicode_width.c rogue-icon.rc rogue-clone-ii.ico; do cp -p "windows/$f" "$stage/windows/"; done
for f in README_ja.txt README_en.txt; do cp -p "windows/dist/$f" "$stage/windows/dist/"; done
cp -p tools/dist.sh "$stage/tools/"
for f in build.yml build-core.yml prepare-release.yml release-core.yml; do cp -p ".github/workflows/$f" "$stage/.github/workflows/"; done
cp -p scripts/prepare-release-assets.py "$stage/scripts/"
cp -p homebrew/templates/rogue-c2.rb.in "$stage/homebrew/templates/"
case "$mode" in
src)
    tar -C "$tmp" -czf "$tmp/$name.tar.gz" "$name"
    mv -f "$tmp/$name.tar.gz" "$root/$name.tar.gz"
    printf '%s\n' "$name.tar.gz"
    ;;
win|win-tree)
    # Build in a fresh tree: no personal paths, stale flags or old binaries.
    if [ "$mode" = win ]; then
        command -v zip >/dev/null || { echo 'dist.win requires zip' >&2; exit 1; }
    elif [ -e "$root/dist-artifact" ] || [ -L "$root/dist-artifact" ]; then
        echo 'dist-artifact already exists; leaving it untouched.' >&2
        exit 1
    fi
    (cd "$stage"; env -u MAKEFLAGS -u MFLAGS -u MAKEOVERRIDES make -f Makefile.win all PROGRAM=rogueclone2 FILEDIR= SAVEDIR= SCOREDIR= ERRORDIR= SCREENDIR= SAVE_FILE= SAVE_DIR= SCORE_FILE= SCORE_DIR= ERROR_FILE= ERROR_DIR= SCREEN_FILE= SCREEN_DIR= FILE_PREFIX=rogueclone2 SAVEFILE=rogueclone2.save SCOREFILE=rogueclone2.scores ERRORFILE=rogueclone2.esave SCREENFILE=rogueclone2.screen DEFAULT_LANGUAGE=0 LDFLAGS=-static)
    mkdir "$tmp/Rogue Clone II"
    cp "$stage/rogueclone2.exe" "$stage/windows/dist/README_ja.txt" "$stage/windows/dist/README_en.txt" "$stage/LICENSE.txt" "$tmp/Rogue Clone II/"
    if [ "$mode" = win-tree ]; then
        mkdir "$stage/dist-artifact"
        mv "$tmp/Rogue Clone II" "$stage/dist-artifact/"
        mv "$stage/dist-artifact" "$root/"
        printf '%s\n' 'Created dist-artifact/'
    else
        (cd "$tmp"; zip -q -r "$name.zip" 'Rogue Clone II')
        mv -f "$tmp/$name.zip" "$root/$name.zip"
        printf '%s\n' "$name.zip"
    fi
    ;;
*) exit 2;;
esac
