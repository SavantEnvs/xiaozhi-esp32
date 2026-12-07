#!/usr/bin/env bash
#
# mayhem/build.sh — host (off-device) builds of xiaozhi-esp32's parsers for fuzzing.
#
# Upstream is ESP-IDF firmware with no host build. Like upstream's own host tests
# (scripts/tests/test_*.py), each target compiles the real main/ sources against small stub
# headers (mayhem/harnesses/*_stubs) and the system cJSON / mbedTLS (apt). The project sources
# are compiled with $SANITIZER_FLAGS $DEBUG_FLAGS together with each harness. The functional
# oracle (mayhem/tests/oracle.cc) is built separately with normal flags for mayhem/test.sh.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS

cd "$SRC"
H="$SRC/mayhem/harnesses"
OUT="$SRC/mayhem/out"            # gitignored by mayhem/.gitignore
OBJ="$OUT/obj"
mkdir -p "$OBJ"

FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -O1"
CJSON_INC="-I/usr/include/cjson"
mkdir -p "$OBJ/fz" "$OBJ/sa"

# Every source (project + harness) is compiled twice: with SanitizerCoverage for the
# libFuzzer binary (fz/) and without it for the -standalone reproducer (sa/), so the
# reproducer also links when SANITIZER_FLAGS is empty.
# obj <cc> <src> <name> <flags...>
obj() {
  local cc="$1" src="$2" name="$3"; shift 3
  $cc $FLAGS -fsanitize=fuzzer-no-link "$@" -c "$src" -o "$OBJ/fz/$name.o"
  $cc $FLAGS "$@" -c "$src" -o "$OBJ/sa/$name.o"
}
$CC  $FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OBJ/standalone_main.o"
$CXX $FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OBJ/lsan_off.o"

# link <name> <objnames...>: fuzzer binary + -standalone reproducer, in /mayhem ($LIBS appended)
link() {
  local name="$1"; shift
  local fz=() sa=()
  for o in "$@"; do fz+=("$OBJ/fz/$o.o"); sa+=("$OBJ/sa/$o.o"); done
  $CXX $FLAGS $LIB_FUZZING_ENGINE "${fz[@]}" "$OBJ/lsan_off.o" $LIBS -o "$SRC/$name"
  $CXX $FLAGS "$OBJ/standalone_main.o" "${sa[@]}" "$OBJ/lsan_off.o" $LIBS -o "$SRC/$name-standalone"
}

# 1) MCP JSON-RPC server: mcp_server.cc + mcp_tools.cc + press_to_talk_mcp_tool.cc
MCP_CXXFLAGS="-std=c++23 -fno-exceptions $CJSON_INC -I$H/mcp_stubs -I$SRC/main -I$SRC/main/boards/common -include $H/mcp_stubs/platform.h"
for f in main/mcp_server.cc main/mcp_tools.cc main/boards/common/press_to_talk_mcp_tool.cc mayhem/harnesses/fuzz_mcp_server.cc; do
  obj "$CXX" "$SRC/$f" "mcp_$(basename "$f" .cc)" $MCP_CXXFLAGS
done
LIBS="-lcjson -lmbedcrypto" link fuzz_mcp_server mcp_mcp_server mcp_mcp_tools mcp_press_to_talk_mcp_tool mcp_fuzz_mcp_server

# 2) Ogg/Opus demuxer
OGG_CXXFLAGS="-std=c++20 -I$H/gif_stubs -I$SRC/main/audio/demuxer"
obj "$CXX" "$SRC/main/audio/demuxer/ogg_demuxer.cc" ogg_demuxer $OGG_CXXFLAGS
obj "$CXX" "$H/fuzz_ogg_demuxer.cc" fuzz_ogg_demuxer $OGG_CXXFLAGS
LIBS="" link fuzz_ogg_demuxer ogg_demuxer fuzz_ogg_demuxer

# 3) GIF decoder (C)
GIF_CFLAGS="-std=gnu11 -DLV_GIF_CACHE_DECODE_DATA=0 -I$H/gif_stubs -I$SRC/main/display/lvgl_display/gif"
obj "$CC" "$SRC/main/display/lvgl_display/gif/gifdec.c" gifdec $GIF_CFLAGS
obj "$CC" "$H/fuzz_gifdec.c" fuzz_gifdec $GIF_CFLAGS
LIBS="" link fuzz_gifdec gifdec fuzz_gifdec

# 4) Web-search response reader/formatters (header-only)
obj "$CXX" "$H/fuzz_web_search_format.cc" fuzz_web_search_format -std=c++23 $CJSON_INC -I$SRC/main
LIBS="-lcjson" link fuzz_web_search_format fuzz_web_search_format

# 5) WebSocket protocol: server frame handling (websocket_protocol.cc + protocol.cc)
WS_CXXFLAGS="-std=c++23 -fno-exceptions $CJSON_INC -I$H/ws_stubs -I$SRC/main/protocols"
obj "$CXX" "$SRC/main/protocols/websocket_protocol.cc" ws_websocket_protocol $WS_CXXFLAGS
obj "$CXX" "$SRC/main/protocols/protocol.cc" ws_protocol $WS_CXXFLAGS
obj "$CXX" "$H/fuzz_websocket_protocol.cc" ws_fuzz $WS_CXXFLAGS
LIBS="-lcjson" link fuzz_websocket_protocol ws_websocket_protocol ws_protocol ws_fuzz

# 6) Server-pushed font glyphs (text_glyph_payload.cc; mbedTLS base64)
GLYPH_CXXFLAGS="-std=c++23 -fno-exceptions $CJSON_INC -I$H/glyph_stubs -I$SRC/main"
obj "$CXX" "$SRC/main/protocols/text_glyph_payload.cc" glyph_payload $GLYPH_CXXFLAGS
obj "$CXX" "$H/fuzz_text_glyph_payload.cc" glyph_fuzz $GLYPH_CXXFLAGS
LIBS="-lcjson -lmbedcrypto" link fuzz_text_glyph_payload glyph_payload glyph_fuzz

# 5b) MQTT + UDP transport: mqtt_protocol.cc (+ protocol.cc); real mbedTLS PSA (AES-CTR, HMAC)
MQTT_CXXFLAGS="-std=c++23 -fno-exceptions $CJSON_INC -I$H/mqtt_stubs -I$SRC/main/protocols"
obj "$CXX" "$SRC/main/protocols/mqtt_protocol.cc" mqtt_mqtt_protocol $MQTT_CXXFLAGS
obj "$CXX" "$SRC/main/protocols/protocol.cc" mqtt_protocol_base $MQTT_CXXFLAGS
obj "$CXX" "$H/fuzz_mqtt_protocol.cc" mqtt_fuzz $MQTT_CXXFLAGS
LIBS="-lcjson -lmbedcrypto" link fuzz_mqtt_protocol mqtt_mqtt_protocol mqtt_protocol_base mqtt_fuzz

# 5c) OTA / activation check: Ota::CheckVersion parsing the OTA server's JSON response
#     (main/ota.cc + the real main/settings.cc over an in-memory NVS; protocol.cc reused from 5).
OTA_CXXFLAGS="-std=c++23 -fno-exceptions $CJSON_INC -I$H/ota_stubs -I$SRC/main"
obj "$CXX" "$SRC/main/ota.cc" ota_ota $OTA_CXXFLAGS -include "$H/ota_stubs/host_ota.h"
obj "$CXX" "$SRC/main/settings.cc" ota_settings $OTA_CXXFLAGS
obj "$CXX" "$H/fuzz_ota_check_version.cc" ota_fuzz $OTA_CXXFLAGS
LIBS="-lcjson" link fuzz_ota_check_version ota_ota ota_settings ws_protocol ota_fuzz

# 5d) assets.bin partition image: Assets::Download + InitializePartition + Apply (main/assets.cc
#     + lvgl_font.cc), with upstream's scripts/tests/test_assets.py flags (-funsigned-char matches
#     the firmware's checksum).
ASSETS_CXXFLAGS="-std=c++17 -fno-exceptions -fno-rtti -funsigned-char -DHAVE_LVGL=1 -DTEXT_FONT_SIZE=16 -DTEXT_FONT_BPP=4 $CJSON_INC -I$H/assets_stubs -I$SRC/main -I$SRC/main/display -I$SRC/main/display/lvgl_display -include $H/assets_stubs/platform.h"
obj "$CXX" "$SRC/main/assets.cc" assets_assets $ASSETS_CXXFLAGS
obj "$CXX" "$SRC/main/display/lvgl_display/lvgl_font.cc" assets_lvgl_font $ASSETS_CXXFLAGS
obj "$CXX" "$H/fuzz_assets.cc" assets_fuzz $ASSETS_CXXFLAGS
LIBS="-lcjson" link fuzz_assets assets_assets assets_lvgl_font assets_fuzz

# 7) Functional oracle for mayhem/test.sh: the same sources, NORMAL flags (no sanitizers).
T="$OUT/oracle"; mkdir -p "$T"
$CC  -O1 $COVERAGE_FLAGS $GIF_CFLAGS -c "$SRC/main/display/lvgl_display/gif/gifdec.c" -o "$T/gifdec.o"
for f in main/mcp_server.cc main/mcp_tools.cc main/boards/common/press_to_talk_mcp_tool.cc; do
  $CXX -O1 $COVERAGE_FLAGS $MCP_CXXFLAGS -c "$SRC/$f" -o "$T/mcp_$(basename "$f" .cc).o"
done
$CXX -O1 $COVERAGE_FLAGS -std=c++20 -I$H/gif_stubs -c "$SRC/main/audio/demuxer/ogg_demuxer.cc" -o "$T/ogg_demuxer.o"
$CXX -O1 $COVERAGE_FLAGS $MCP_CXXFLAGS -I$SRC/main/audio/demuxer -I$H/gif_stubs -I$SRC/main/display/lvgl_display/gif \
  -c "$SRC/mayhem/tests/oracle.cc" -o "$T/oracle.o"
$CXX $COVERAGE_FLAGS "$T"/*.o -lcjson -lmbedcrypto -o "$OUT/oracle_test"
TW="$OUT/oracle_ws"; mkdir -p "$TW"
for f in main/protocols/websocket_protocol.cc main/protocols/protocol.cc mayhem/tests/oracle_ws.cc; do
  $CXX -O1 $COVERAGE_FLAGS $WS_CXXFLAGS -c "$SRC/$f" -o "$TW/$(basename "$f" .cc).o"
done
$CXX $COVERAGE_FLAGS "$TW"/*.o -lcjson -o "$OUT/oracle_ws_test"
TG="$OUT/oracle_glyph"; mkdir -p "$TG"
for f in main/protocols/text_glyph_payload.cc mayhem/tests/oracle_glyph.cc; do
  $CXX -O1 $COVERAGE_FLAGS $GLYPH_CXXFLAGS -c "$SRC/$f" -o "$TG/$(basename "$f" .cc).o"
done
$CXX $COVERAGE_FLAGS "$TG"/*.o -lcjson -lmbedcrypto -o "$OUT/oracle_glyph_test"
echo "build.sh: done"
