#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's own GoogleTest suite (every *_test that tests/CMakeLists.txt registers), built by
# build.sh with normal flags in build/mayhem-tests. Run the way upstream CI's "Run tests" step does:
# each binary in turn, QT_QPA_PLATFORM=offscreen, from the tests build dir. Their EXPECT_EQs assert
# parsed values (Cast frames, UPnP/SSDP/GENA, Plex JSON, network-remote messages, AirPlay codecs,
# LRC, playlists, ...), so a neutered parser fails them.
TDIR="$SRC/build/mayhem-tests/tests"
export QT_QPA_PLATFORM=offscreen

# Tests that cannot pass in the image, each with its reason. `bin` drops a whole binary,
# `bin:Suite.Case` one gtest case (passed to --gtest_filter as a negative pattern).
EXCLUDE=(
  # none: every test passes in the image. gstdecodeaudioonly_test GTEST_SKIPs itself (no
  # matroska/jpeg GStreamer elements), which counts as skipped, not passed.
)

mapfile -t BINS < <(find "$TDIR" -maxdepth 1 -type f -executable -name '*_test' -printf '%f\n' 2>/dev/null | sort)
# tests/CMakeLists.txt registers ~60 test binaries on Linux; far fewer means build.sh broke.
if [ "${#BINS[@]}" -lt 50 ]; then
  echo "only ${#BINS[@]} test binaries in $TDIR (build.sh should have built ~60)" >&2
  emit_ctrf googletest 0 1 0
  exit 1
fi

passed=0; failed=0; skipped=0
log="$(mktemp)"
cd "$TDIR"
for b in "${BINS[@]}"; do
  filter=""; skip_bin=0
  for e in "${EXCLUDE[@]}"; do
    case "$e" in
      "$b") skip_bin=1 ;;
      "$b":*) filter="${filter:+$filter:}${e#*:}" ;;
    esac
  done
  if [ "$skip_bin" -eq 1 ]; then echo "=== $b: excluded"; skipped=$((skipped + 1)); continue; fi
  echo "=== $b"
  if [ -n "$filter" ]; then
    "./$b" "--gtest_filter=-$filter" >"$log" 2>&1; rc=$?
  else
    "./$b" >"$log" 2>&1; rc=$?
  fi
  cat "$log"
  p=$(sed -n 's/^\[  PASSED  \] \([0-9]*\) test.*/\1/p' "$log" | tail -1)
  f=$(sed -n 's/^\[  FAILED  \] \([0-9]*\) test.*/\1/p' "$log" | tail -1)
  s=$(sed -n 's/^\[  SKIPPED \] \([0-9]*\) test.*/\1/p' "$log" | tail -1)
  p=${p:-0}; f=${f:-0}; s=${s:-0}
  # A binary that crashed, exited early or ran nothing is a failure, not a pass.
  if [ "$rc" -ne 0 ] && [ "$f" -eq 0 ]; then f=1; fi
  if [ "$p" -eq 0 ] && [ "$f" -eq 0 ] && [ "$s" -eq 0 ]; then f=1; fi
  [ "$f" -eq 0 ] || echo "!!! $b: $f failed (rc=$rc)"
  passed=$((passed + p)); failed=$((failed + f)); skipped=$((skipped + s))
done
rm -f "$log"
emit_ctrf googletest "$passed" "$failed" "$skipped"
