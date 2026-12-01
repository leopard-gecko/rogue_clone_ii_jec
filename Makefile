ifeq ($(MSYSTEM),UCRT64)
include Makefile.win
else
ROGUE_OBJS = curses.o hit.o init.o inventory.o level.o machdep.o main.o \
    message.o monster.o move.o object.o pack.o play.o random.o ring.o \
    room.o save.o score.o spec_hit.o throw.o trap.o use.o zap.o jec/unicode_text.o jec/language.o

.DEFAULT_GOAL := all
-include config.mk

CC ?= cc
prefix ?= /usr/local
PREFIX ?= $(prefix)
exec_prefix ?= $(PREFIX)
datarootdir ?= $(PREFIX)/share
datadir ?= $(datarootdir)
bindir ?= $(exec_prefix)/bin
mandir ?= $(datarootdir)/man
man6dir ?= $(mandir)/man6
docdir ?= $(datarootdir)/doc/$(PROGRAM)
BINDIR ?= $(bindir)
MANDIR ?= $(man6dir)
DOCDIR ?= $(docdir)
DESTDIR ?=
INSTALL ?= install
INSTALL_PROGRAM ?= $(INSTALL) -m 755
INSTALL_DATA ?= $(INSTALL) -m 644
INSTALL_DIR ?= $(INSTALL) -d

# Build-time file naming.
#
# PROGRAM controls the executable name.  PROG is accepted as a
# shorter alias for PROGRAM.  By default the executable is named
# rogue and the generated files are named after PROGRAM:
#
#   make PROGRAM=rogueclone2
#   make PROG=rogueclone2
#
# either command creates rogueclone2 and uses these built-in defaults:
#   rogueclone2.save    normal save-file prompt default
#   rogueclone2.scores  score file
#   rogueclone2.esave   emergency save file
#   rogueclone2.screen  screen dump file
#
# The old no-default-save behavior can be restored with SAVEFILE=.
# FILEDIR is a common directory for all generated files.  Per-file
# directories override it.  Absolute paths and paths beginning with ~ do
# not use the directory variables.
PROG ?=
CONFIG_PROGRAM ?= rogue
PROGRAM ?= $(if $(PROG),$(PROG),$(CONFIG_PROGRAM))
ifeq ($(PROGRAM),jec)
$(error PROGRAM jec is reserved for JEC sources)
endif
FILE_PREFIX ?= $(PROGRAM)
FILEDIR ?=

SAVEFILE ?= $(FILE_PREFIX).save
SCOREFILE ?= $(FILE_PREFIX).scores
ERRORFILE ?= $(FILE_PREFIX).esave
SCREENFILE ?= $(FILE_PREFIX).screen

SAVEDIR ?= $(FILEDIR)
SCOREDIR ?= $(FILEDIR)
ERRORDIR ?= $(FILEDIR)
SCREENDIR ?= $(FILEDIR)

# Compatibility aliases for earlier option names.
SAVE_FILE ?=
SAVE_DIR ?=
SCORE_FILE ?=
SCORE_DIR ?=
ERROR_FILE ?=
ERROR_DIR ?=
SCREEN_FILE ?=
SCREEN_DIR ?=
ifneq ($(SAVE_FILE),)
SAVEFILE := $(SAVE_FILE)
endif
ifneq ($(SAVE_DIR),)
SAVEDIR := $(SAVE_DIR)
endif
ifneq ($(SCORE_FILE),)
SCOREFILE := $(SCORE_FILE)
endif
ifneq ($(SCORE_DIR),)
SCOREDIR := $(SCORE_DIR)
endif
ifneq ($(ERROR_FILE),)
ERRORFILE := $(ERROR_FILE)
endif
ifneq ($(ERROR_DIR),)
ERRORDIR := $(ERROR_DIR)
endif
ifneq ($(SCREEN_FILE),)
SCREENFILE := $(SCREEN_FILE)
endif
ifneq ($(SCREEN_DIR),)
SCREENDIR := $(SCREEN_DIR)
endif

# Quote whole shell arguments and expand leading ~/ without splitting spaces.
ifeq ($(strip $(HOME)),)
ifneq ($(filter ~ ~/%,$(FILEDIR) $(SAVEDIR) $(SCOREDIR) $(ERRORDIR) $(SCREENDIR) $(SAVEFILE) $(SCOREFILE) $(ERRORFILE) $(SCREENFILE)),)
$(error HOME is required for paths beginning with ~)
endif
endif
shell_quote = '$(subst ','"'"',$(1))'
# Avoid shell ${parameter#pattern} here: GNU make 3.81 (macOS) can
# treat the hash as the start of a Makefile comment inside $(shell ...).
expand_home = $(shell p=$(call shell_quote,$(1)); if [ "$$p" = '~' ]; then printf '%s' "$$HOME"; elif [ "$$(printf '%.2s' "$$p")" = '~/' ]; then printf '%s%s' "$${HOME%/}" "$$(printf '%s' "$$p" | cut -c2-)"; else printf '%s' "$$p"; fi)
is_absolute = $(filter /% ~%,$(firstword $(1)))
join_path = $(if $(strip $(1)),$(if $(and $(strip $(2)),$(if $(call is_absolute,$(1)),,1)),$(2)/$(1),$(1)))
BUILT_SAVEFILE := $(call expand_home,$(call join_path,$(SAVEFILE),$(SAVEDIR)))
BUILT_SCOREFILE := $(call expand_home,$(call join_path,$(SCOREFILE),$(SCOREDIR)))
BUILT_ERRORFILE := $(call expand_home,$(call join_path,$(ERRORFILE),$(ERRORDIR)))
BUILT_SCREENFILE := $(call expand_home,$(call join_path,$(SCREENFILE),$(SCREENDIR)))

# Keep each directory as one shell argument, even when it contains spaces.
file_dir_for = $(if $(and $(strip $(1)),$(strip $(2)),$(if $(call is_absolute,$(1)),,1)),$(call shell_quote,$(call expand_home,$(2))))
FILE_DIRS := $(call file_dir_for,$(SAVEFILE),$(SAVEDIR)) $(call file_dir_for,$(SCOREFILE),$(SCOREDIR)) $(call file_dir_for,$(ERRORFILE),$(ERRORDIR)) $(call file_dir_for,$(SCREENFILE),$(SCREENDIR))

# Keep POSIX port flags regardless of user CFLAGS.
CFLAGS ?= -g
CPPFLAGS ?=
LDFLAGS ?=
PORT_CFLAGS ?= -std=gnu11 -fwrapv -Wall -Wextra -Werror=implicit-function-declaration -Werror=implicit-int -Werror=return-type
PORT_CPPFLAGS ?= -DUNIX -DUNIX_POSIX
DEFAULT_LANGUAGE ?= 0
ifeq ($(filter $(DEFAULT_LANGUAGE),0 1 2),)
$(error DEFAULT_LANGUAGE must be 0 (auto), 1 (Japanese), or 2 (English))
endif
LANG_CPPFLAGS = -DDEFAULT_LANGUAGE=$(DEFAULT_LANGUAGE)
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
CURSES_CFLAGS ?=
CURSES_LIBS ?= -lncurses
else
CURSES_CFLAGS ?= $(shell pkg-config --cflags ncursesw 2>/dev/null)
CURSES_LIBS ?= $(shell pkg-config --libs ncursesw 2>/dev/null || printf '%s' -lncursesw)
endif
LIBS ?= $(CURSES_LIBS)
# C string quoting for generated filedefs.h.
c_string = $(subst ",\",$(subst \,\\,$(1)))

.PHONY: all clean distclean install uninstall reinstall install-file-dirs FORCE japanese english original

all: $(PROGRAM)

# Clone II keeps its existing game rules and options for every language.
japanese:
	$(MAKE) all DEFAULT_LANGUAGE=1

english:
	$(MAKE) all DEFAULT_LANGUAGE=2

original:
	$(MAKE) all DEFAULT_LANGUAGE=$(if $(filter command line,$(origin DEFAULT_LANGUAGE)),$(DEFAULT_LANGUAGE),2)

filedefs.h: FORCE
	@set -e; tmp=$@.tmp; \
	if [ $$(printf %s $(call shell_quote,$(BUILT_SAVEFILE)) | wc -c) -gt 253 ]; then echo "Default save path is too long (maximum 253 bytes)" >&2; exit 1; fi; \
	{ \
		printf '%s\n' '/* Automatically generated by Makefile. Do not edit. */' \
		    '#ifndef ROGUE_FILEDEFS_H' '#define ROGUE_FILEDEFS_H' \
		    $(call shell_quote,#define SAVEFILE "$(call c_string,$(BUILT_SAVEFILE))") \
		    $(call shell_quote,#define SCOREFILE "$(call c_string,$(BUILT_SCOREFILE))") \
		    $(call shell_quote,#define ERRORFILE "$(call c_string,$(BUILT_ERRORFILE))") \
		    $(call shell_quote,#define SCREENFILE "$(call c_string,$(BUILT_SCREENFILE))") '#endif'; \
	} > "$$tmp"; \
	if test -f $@ && cmp -s "$$tmp" $@; then rm -f "$$tmp"; else mv -f "$$tmp" $@; fi

# Also rebuild if configure/compiler flags change, not just file names.
buildflags.stamp: FORCE
	@set -e; printf '%s\n' $(call shell_quote,$(CC) $(CFLAGS) $(CPPFLAGS) $(PORT_CFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) $(LDFLAGS) $(LIBS)) > $@.tmp; \
	if test -f $@ && cmp -s $@.tmp $@; then rm -f $@.tmp; else mv -f $@.tmp $@; fi

FORCE:

$(ROGUE_OBJS): filedefs.h buildflags.stamp Makefile jec/unicode_text.h jec/language.h jec/version.h

$(PROGRAM): $(ROGUE_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(ROGUE_OBJS) $(LIBS) -o $(PROGRAM)

curses.o: curses.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c curses.c -o $@

hit.o: hit.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c hit.c -o $@

init.o: init.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c init.c -o $@

inventory.o: inventory.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c inventory.c -o $@

level.o: level.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c level.c -o $@

machdep.o: machdep.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c machdep.c -o $@

main.o: main.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c main.c -o $@

message.o: message.c rogue.h jec/version.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c message.c -o $@

monster.o: monster.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c monster.c -o $@

move.o: move.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c move.c -o $@

object.o: object.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c object.c -o $@

pack.o: pack.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c pack.c -o $@

play.o: play.c rogue.h jec/version.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c play.c -o $@

random.o: random.c
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c random.c -o $@

ring.o: ring.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c ring.c -o $@

room.o: room.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c room.c -o $@

save.o: save.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c save.c -o $@

score.o: score.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c score.c -o $@

spec_hit.o: spec_hit.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c spec_hit.c -o $@

throw.o: throw.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c throw.c -o $@

trap.o: trap.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c trap.c -o $@

use.o: use.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c use.c -o $@

zap.o: zap.c rogue.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -c zap.c -o $@

jec/unicode_text.o: jec/unicode_text.c rogue.h jec/unicode_text.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -I. -c jec/unicode_text.c -o $@

jec/language.o: jec/language.c rogue.h jec/language.h
	$(CC) $(CFLAGS) $(PORT_CFLAGS) $(CPPFLAGS) $(PORT_CPPFLAGS) $(LANG_CPPFLAGS) $(CURSES_CFLAGS) -I. -c jec/language.c -o $@

install: all
	$(MAKE) install-file-dirs
	$(INSTALL_DIR) $(call shell_quote,$(DESTDIR)$(BINDIR))
	$(INSTALL_PROGRAM) $(call shell_quote,$(PROGRAM)) $(call shell_quote,$(DESTDIR)$(BINDIR)/$(PROGRAM))
	$(INSTALL_DIR) $(call shell_quote,$(DESTDIR)$(MANDIR))
	$(INSTALL_DATA) rogue.6 $(call shell_quote,$(DESTDIR)$(MANDIR)/$(PROGRAM).6)
	$(INSTALL_DIR) $(call shell_quote,$(DESTDIR)$(DOCDIR))
	$(INSTALL_DATA) readme README.md README_en.md LICENSE.txt $(call shell_quote,$(DESTDIR)$(DOCDIR))/

# Create FILEDIR/SAVEDIR/SCOREDIR/ERRORDIR/SCREENDIR only during install.
# This intentionally does not run for a plain build.
install-file-dirs:
	@set -e; for d in $(FILE_DIRS); do \
		case "$$d" in \.) continue ;; /*) d=$(call shell_quote,$(DESTDIR))"$$d" ;; *) if [ -n $(call shell_quote,$(DESTDIR)) ]; then d=$(call shell_quote,$(DESTDIR))/"$$d"; fi ;; esac; \
		mkdir -p "$$d"; \
	done

uninstall:
	rm -f $(call shell_quote,$(DESTDIR)$(BINDIR)/$(PROGRAM))
	rm -f $(call shell_quote,$(DESTDIR)$(MANDIR)/$(PROGRAM).6)
	rm -f $(foreach f,readme README.md README_en.md LICENSE.txt,$(call shell_quote,$(DESTDIR)$(DOCDIR)/$(f)))
	@rmdir $(call shell_quote,$(DESTDIR)$(DOCDIR)) 2>/dev/null || true

reinstall: uninstall
	$(MAKE) install

clean:
	rm -f $(ROGUE_OBJS) unicode_text.o language.o "$(PROGRAM)" rogue filedefs.h filedefs.h.tmp buildflags.stamp buildflags.stamp.tmp

distclean: clean
	rm -f config.mk config.log config.mk.tmp

include dist.mk
endif # UCRT64
