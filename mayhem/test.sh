#!/usr/bin/env bash
# mayhem/test.sh — run upstream's host test suite plus the known-answer oracles build.sh
# built, and report one CTRF summary.
#
# 1) Upstream's suite: scripts/tests (24 files), exactly as upstream CI runs it
#    (.github/workflows/build.yml: `python -m unittest discover -s scripts/tests -v`), via
#    mayhem/tests/run_upstream_tests.py, which prints one PASS/FAIL/SKIP line per test.
#    By design several of these tests (test_mcp_server, test_assets, test_ogg_demuxer,
#    test_gif_open, test_web_search_format, ...) compile their own small host driver against
#    the real main/ sources in setUpClass; that is the suite's design, not a build in test.sh.
#    No test is excluded. Upstream's own skip: test_ota_url.UrlTests needs ESP-IDF's
#    components/http_parser ($IDF_PATH), and ESP-IDF is not in the image.
# 2) Extras: the hand-written known-answer oracles (mayhem/out/oracle_*_test). They assert
#    parsed values (MCP responses + tool side effects, server-hello fields, v1/v2/v3 audio
#    payloads, glyphs, Ogg packet sizes/rate/duration, decoded GIF pixels, formatted search
#    text).
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"
EXPECTED=25   # 13 oracle_test + 8 oracle_ws_test + 4 oracle_glyph_test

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

out=""; rc=0
for runner in "$SRC/mayhem/out/oracle_test" "$SRC/mayhem/out/oracle_ws_test" "$SRC/mayhem/out/oracle_glyph_test"; do
  if [ ! -x "$runner" ]; then
    echo "test.sh: $runner missing (build.sh should have built it)" >&2
    rc=1; continue
  fi
  scratch=$(mktemp -d)
  o=$(cd "$scratch" && "$runner" 2>&1) || rc=1
  rm -rf "$scratch"
  out+="$o"$'\n'
done
echo "$out"
passed=$(grep -c '^PASS ' <<<"$out")
failed=$(grep -c '^FAIL ' <<<"$out")
# Any test that did not report (crash, early exit) counts as failed.
missing=$(( EXPECTED - passed - failed ))
[ "$missing" -gt 0 ] && failed=$(( failed + missing ))
[ "$rc" -ne 0 ] && [ "$failed" -eq 0 ] && failed=1

# Upstream suite (needs $CXX; the image's is clang++).
: "${CXX:=clang++}" ; : "${CC:=clang}" ; export CXX CC
utlog=$(mktemp)
ut=$(python3 -B "$SRC/mayhem/tests/run_upstream_tests.py" 2>"$utlog"); urc=$?
grep '^UT ' <<<"$ut" | grep -v '^UT PASS' || true
summary=$(grep '^UT-SUMMARY ' <<<"$ut")
echo "${summary:-UT-SUMMARY missing}"
if [ -z "$summary" ]; then
  echo "test.sh: upstream unittest run produced no summary (rc=$urc)" >&2
  tail -40 "$utlog" >&2
  failed=$(( failed + 1 )); uskip=0
else
  up=$(sed -n 's/.*passed=\([0-9]*\).*/\1/p' <<<"$summary")
  uf=$(sed -n 's/.*failed=\([0-9]*\).*/\1/p' <<<"$summary")
  uskip=$(sed -n 's/.*skipped=\([0-9]*\).*/\1/p' <<<"$summary")
  passed=$(( passed + up )); failed=$(( failed + uf ))
  [ "$urc" -ne 0 ] && [ "$uf" -eq 0 ] && failed=$(( failed + 1 ))
fi
[ "$failed" -gt 0 ] && tail -60 "$utlog"
rm -f "$utlog"
emit_ctrf unittest+oracle "$passed" "$failed" "$uskip"
