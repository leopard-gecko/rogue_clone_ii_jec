# Package only the source distribution manifest, not local game data or builds.
JEC_VERSION := $(shell awk '/ROGUE_JEC_VERSION "/ {gsub(/"/, "", $$3); print $$3}' jec/version.h)
DIST_SRC_NAME ?= rogue_clone-ii.jec.$(JEC_VERSION)_src
DIST_WIN_NAME ?= rogue_clone-ii.jec.$(JEC_VERSION)_win
.PHONY: dist.src
dist.src:
	@sh tools/dist.sh src "$(DIST_SRC_NAME)"
