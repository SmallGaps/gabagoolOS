#!/bin/sh
# The UI harness uses macOS malloc statistics and clock_gettime. Uses the
# simulator's own feature flags and lists of sources. No window or R1 needed.
#   apps/sloppy/tests/run-scroll-test.sh
#   SANITIZERS=address,undefined apps/sloppy/tests/run-scroll-test.sh
set -eu
repo=$(CDPATH='' cd -- "$(dirname -- "$0")/../../.." && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/sloppy-scroll.XXXXXX")
trap 'rm -rf "$work"' EXIT HUP INT TERM
cd "$work"
# configure selects Homebrew gcc-15 on Darwin, but this test builds with clang.
mkdir bin
printf '#!/bin/sh\nexec clang "$@"\n' >bin/gcc-15
printf '#!/bin/sh\nexec ar "$@"\n' >bin/gcc-ar-15
printf '#!/bin/sh\nexec clang -E "$@"\n' >bin/cpp-15
chmod +x bin/*
export PATH="$work/bin:$PATH"
"$repo/tools/configure" --target=hibyr1 --type=s >configure.log 2>&1 || { cat configure.log; exit 1; }
cat >scroll.make <<'MAKE'
override CC := clang
override AR := ar
override GCCOPTS := $(filter -std=% -I% -D%,$(GCCOPTS)) -O2 -g -w -D_DARWIN_C_SOURCE -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -Wno-incompatible-function-pointer-types
DEFINES += -DSIM_ROOT=\"$(BUILDDIR)/card\" -DAB_REPEAT_ENABLE
ifneq ($(SANITIZERS),)
override GCCOPTS += -fsanitize=$(SANITIZERS) -fno-omit-frame-pointer
endif
# ui_test includes sloppy.c and supplies fake playback, art and library services.
UI := $(APPSDIR)/sloppy
TEST_SRC := $(UI)/tests/ui_test.c $(filter-out $(addprefix $(UI)/,sloppy.c sloppy_art.c sloppy_lib.c sloppy_ir.c sloppy_ir_dsp.c sloppy_conv.c),$(filter $(UI)/%.c,$(SRC)))
TEST_SRC += $(addprefix $(FIRMDIR)/common/,inflate.c adler32.c crc32.c)
ui-test: $(call c2obj,$(TEST_SRC)) $(LVGLLIB)
	@# The harness calls __sanitizer_print_stack_trace even in an optimized build.
	@$(CC) -Wl,-dead_strip -fsanitize=$(or $(SANITIZERS),undefined) -o $@ $^
thumb-test: $(call c2obj,$(UI)/tests/art_scaled_test.c)
	@$(CC) -Wl,-dead_strip -fsanitize=$(or $(SANITIZERS),undefined) -o $@ $^
MAKE
make -s -f Makefile -f scroll.make -j"${JOBS:-8}" NODEPS=1 ui-test thumb-test >build.log 2>&1 || { tail -50 build.log; exit 1; }
mkdir -p thumb-card/.rockbox
./thumb-test "$work/thumb-card"
SLOPPY_SCROLL_TEST=1 ./ui-test
