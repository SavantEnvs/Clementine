#!/usr/bin/env bash
# mayhem/build.sh: build Clementine's untrusted-input parser targets and upstream's test suite.
#
# Clementine's only library, clementine_lib, is ~1700 Qt/GStreamer translation units with a large
# dependency set; the parsers fuzzed here (src/songinfo/lrcparser.cpp, the AirPlay bplist/TLV8/
# DMAP codecs in src/airplay/, the Sonos topology and UPnP SOAP parsers in src/upnp/) depend only on
# QtCore/QtNetwork (+ the bundled monocypher for airplaycrypto). They are
# compiled from the upstream tree with the project's C++ standard (C++20) and linked directly, so
# the fuzzed code is the real upstream source, instrumented with $SANITIZER_FLAGS.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
cd "$SRC"

QT_CFLAGS="$(pkg-config --cflags Qt6Core Qt6Network) -fPIC"
QT_LIBS="$(pkg-config --libs Qt6Core Qt6Network)"
INC="-I$SRC/src -I$SRC/3rdparty/monocypher -I$SRC/tests"
CXXSTD="-std=c++20"
# SanCov on the parsers and harnesses ($SANITIZER_FLAGS carries no coverage flags).
COV="-fsanitize=fuzzer-no-link"

# build/ is gitignored upstream, so `git clean -ffdX` removes it.
FZ="$SRC/build/mayhem-fuzz"
mkdir -p "$FZ"

LIB_SRCS=(
  src/songinfo/lrcparser.cpp
  src/airplay/airplayplist.cpp
  src/airplay/airplaytlv8.cpp
  src/airplay/airplaydmap.cpp
  src/airplay/airplaycrypto.cpp
  src/upnp/sonostopology.cpp
  src/upnp/upnpsoap.cpp
)
C_SRCS=(
  3rdparty/monocypher/monocypher.c
  3rdparty/monocypher/monocypher-ed25519.c
)

# 1) The parsers, sanitized + DWARF 3.
objs=()
for s in "${LIB_SRCS[@]}"; do
  o="$FZ/$(basename "${s%.*}").o"
  $CXX $CXXSTD $SANITIZER_FLAGS $COV $DEBUG_FLAGS -O1 $QT_CFLAGS $INC -c "$s" -o "$o" &
  objs+=("$o")
done
for s in "${C_SRCS[@]}"; do
  o="$FZ/$(basename "${s%.*}").o"
  $CC $SANITIZER_FLAGS $COV $DEBUG_FLAGS -O1 -fPIC $INC -c "$s" -o "$o" &
  objs+=("$o")
done
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$FZ/lsan_off.o" &
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$FZ/standalone_main.o" &
wait

# 2) Harnesses: libFuzzer binary + run-once standalone reproducer each.
for h in fuzz_lrc_parser fuzz_airplay_plist fuzz_airplay_tlv8 fuzz_airplay_dmap \
         fuzz_sonos_topology fuzz_upnp_soap; do
  $CXX $CXXSTD $SANITIZER_FLAGS $COV $DEBUG_FLAGS -O1 $QT_CFLAGS $INC -c "mayhem/harnesses/$h.cpp" -o "$FZ/$h.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$FZ/$h.o" "${objs[@]}" "$FZ/lsan_off.o" \
    $QT_LIBS -o "$SRC/$h"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$FZ/standalone_main.o" "$FZ/$h.o" "${objs[@]}" "$FZ/lsan_off.o" \
    $QT_LIBS -o "$SRC/$h-standalone"
done

# 4) Targets that need the whole of clementine_lib (remote streaming, Cast, UPnP discovery and
#    events, Plex, podcasts, the network remote): build it with
#    upstream's CMake, sanitized + SanCov. BUILD_WERROR=OFF because clang warns where upstream's
#    gcc CI does not (-Winconsistent-missing-override). Harnesses compile with the flags and link
#    line CMake generated for upstream's lrcparser_test (minus GoogleTest and the test helpers).
LB="$SRC/build/mayhem-lib"
LIBFLAGS="$SANITIZER_FLAGS $COV $DEBUG_FLAGS"
# cmake/Version.cmake parses `git describe --long`, which fails when the checkout carries no tags
# (the fork's CI checkout has none). Pass that string ourselves, with a tagless fallback.
GIT_REV="$(git -c safe.directory="$SRC" -C "$SRC" describe --long 2>/dev/null)" ||
  GIT_REV="1.4.0-0-g$(git -c safe.directory="$SRC" -C "$SRC" rev-parse --short=9 HEAD 2>/dev/null || echo 000000000)"
cmake -S "$SRC" -B "$LB" -G Ninja -DBUILD_WERROR=OFF -DFORCE_GIT_REVISION="$GIT_REV" \
  -DCMAKE_C_FLAGS="$LIBFLAGS" -DCMAKE_CXX_FLAGS="$LIBFLAGS"
ninja -C "$LB" -j"$MAYHEM_JOBS" clementine_lib
cc_cmd="$(ninja -C "$LB" -t commands tests/lrcparser_test | grep -F 'lrcparser_test.cpp.o -c' | tail -1)"
cc_flags="$(sed -e 's/^[^ ]* //' -e 's/ -MD .*$//' -e 's/ -DQT_TESTCASE_[A-Z]*=[^ ]*//g' <<<"$cc_cmd")"
ld_cmd="$(ninja -C "$LB" -t commands tests/lrcparser_test | tail -1)"
ld_libs=()
ld_tail="${ld_cmd#*-o tests/lrcparser_test}"
ld_tail="${ld_tail%% && *}"
for w in $ld_tail; do
  case "$w" in
    *libgmock*|*libgtest*|*libtest_utils*|*libtest_main*|*libQt6Test*) ;;
    /*|-*) ld_libs+=("$w") ;;
    *) ld_libs+=("$LB/$w") ;;
  esac
done
for h in fuzz_media_http_request fuzz_renderer_caps fuzz_cast_channel fuzz_upnp_subscription \
         fuzz_upnp_device fuzz_plex_parser fuzz_podcast_parser fuzz_remote_client; do
  (cd "$LB/tests" && $CXX $cc_flags -I"$SRC/src" -c "$SRC/mayhem/harnesses/$h.cpp" -o "$FZ/$h.o")
  $CXX $LIBFLAGS $LIB_FUZZING_ENGINE "$FZ/$h.o" "$FZ/lsan_off.o" "${ld_libs[@]}" -o "$SRC/$h"
  $CXX $LIBFLAGS "$FZ/standalone_main.o" "$FZ/$h.o" "$FZ/lsan_off.o" "${ld_libs[@]}" -o "$SRC/$h-standalone"
done

# 3) Upstream's own test suite (tests/CMakeLists.txt, ~55 GoogleTest binaries) for mayhem/test.sh:
#    a separate CMake build of clementine_lib and `build_tests` with the project's normal flags
#    (no sanitizers, no SanCov), as upstream CI's "Build tests" step does. build_tests also builds
#    clementine-tagreader, which the tagreader tests start.
TB="$SRC/build/mayhem-tests"
cmake -S "$SRC" -B "$TB" -G Ninja -DBUILD_WERROR=OFF -DFORCE_GIT_REVISION="$GIT_REV" \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
  -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS"
ninja -C "$TB" -j"$MAYHEM_JOBS" build_tests
