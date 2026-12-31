#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
lv="${LVGL_DIR:-$PWD/build/demo-libraries/lvgl}"
lib="${LVGL_LIB:-$work/liblvgl.a}"
echo 'unsigned long millis(void);' > "$work/Arduino.h"
cat > "$work/esp_heap_caps.h" <<'EOF'
#include <stdlib.h>
#define heap_caps_malloc(s,flags) malloc(s)
#define heap_caps_realloc(p,s,flags) realloc(p,s)
#define heap_caps_free(p) free(p)
EOF
if [ ! -f "$lib" ];then
 (cd "$lv"; find src -name '*.c' ! -path 'src/examples/*' ! -path 'src/demos/*' | while read -r f;do
    cc -O0 -I"$work" -c "$f" -o "$work/${f//\//_}.o"
 done)
 ar rcs "$lib" "$work"/*.o
fi
sed -n '/^static lv_disp_draw_buf_t/,/^void panelInit()/p' SportingChance/Panel.h |sed '$d' > "$work/widget.h"
sed -n '/^class PanelCanvas/,/^JPEGDEC jpeg;/p' SportingChance/Visual.h |sed '$d' >> "$work/widget.h"
c++ -std=c++17 -I"$work" -I"$lv" tests/touch.cpp "$lib" -lm -o "$work/check"
"$work/check"
