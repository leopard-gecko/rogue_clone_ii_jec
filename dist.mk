# Package only the source distribution manifest, not local game data or builds.
DIST_SRC_NAME ?= rogue_clone-ii.jec_src
DIST_WIN_NAME ?= rogue_clone-ii.jec_win
.PHONY: dist.src
dist.src:
	@sh tools/dist.sh src "$(DIST_SRC_NAME)"
