# Needs libmgba-dev (Debian/Ubuntu: apt install libmgba-dev)
CFLAGS ?= -O2 -Wall
# Prefers the mGBA 0.11 build from tools/mgba/build_mgba.sh when it exists, so
# `loadstate` reads savestates written by Centaur (0.10 cannot).
MGBA_SRC ?= $(HOME)/git/mgba
ifneq ($(wildcard $(MGBA_SRC)/build/libmgba.*),)
# the library's own compile definitions: its struct layouts depend on them
# (ENABLE_DIRECTORIES is not in the generated flags.h)
CPPFLAGS += -I$(MGBA_SRC)/include -I$(MGBA_SRC)/build/include -I$(MGBA_SRC)/src $(shell pkg-config --cflags libavformat 2>/dev/null) \
	$(filter-out -Dmgba_EXPORTS -DLUA_VERSION_ONLY%,$(shell sed -n 's/^C_DEFINES = //p' $(MGBA_SRC)/build/CMakeFiles/mgba.dir/flags.make))
LDFLAGS += -L$(MGBA_SRC)/build -Wl,-rpath,$(MGBA_SRC)/build
else ifeq ($(shell uname -s),Darwin)
MGBA_PREFIX ?= $(shell brew --prefix mgba)
CPPFLAGS += -I$(MGBA_PREFIX)/include
LDFLAGS += -L$(MGBA_PREFIX)/lib
endif
harness: harness.c portcov_projection.h ../../port/include/bike_peer.h ../../port/include/distribution_peer.h ../../port/include/rfu_code.h ../../port/include/rfu_peer.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -DM_CORE_GBA -DENABLE_VFS -o $@ $< $(LDFLAGS) -lmgba

# Worktree-local output (tools/emu/harness_path.py prefers it). Run from the repository
# root. Written to a temporary file and renamed, so a running harness is never clobbered
# (tools/base.sh builds the shared base's copy, which worktrees link, the same way).
build/emu/harness: tools/emu/harness.c port/include/bike_peer.h port/include/distribution_peer.h port/include/rfu_code.h port/include/rfu_peer.h tools/emu/portcov_projection.h tools/emu/Makefile
	@mkdir -p build/emu
	$(CC) $(CPPFLAGS) $(CFLAGS) -DM_CORE_GBA -DENABLE_VFS -o $@.tmp $< $(LDFLAGS) -lmgba
	@mv -f $@.tmp $@

# Run from the repository root. Separate output: never replace the shared harness.
build/studio/play-host: tools/emu/play.c
	@mkdir -p build/studio
	$(CC) $(CPPFLAGS) $(CFLAGS) -DM_CORE_GBA -DENABLE_VFS -o $@ $< $(LDFLAGS) -lmgba

# Optional typed observations. The shared harness binary is never replaced.
build/studio/experiments/harness: tools/emu/harness.c port/include/bike_peer.h port/include/distribution_peer.h port/include/rfu_code.h port/include/rfu_peer.h tools/emu/portcov_projection.h tools/studio/experiments/observe.c tools/studio/experiments/observe.h tools/studio/experiments/draw_trace.c tools/studio/experiments/draw_trace.h tools/emu/Makefile
	@mkdir -p build/studio/experiments
	@set -e; tmp="$@.$$$$"; trap 'rm -f "$$tmp"' EXIT; \
	$(CC) $(CPPFLAGS) $(CFLAGS) -DM_CORE_GBA -DENABLE_VFS -DSTUDIO_EXPERIMENTS -o "$$tmp" $(filter %.c,$^) $(LDFLAGS) -lmgba; \
	mv "$$tmp" "$@"
