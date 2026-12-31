#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
lv="${LVGL_DIR:-$HOME/Arduino/libraries/lvgl}"
lib="${LVGL_LIB:-$work/liblvgl.a}"
if [ ! -f "$lib" ];then
 (cd "$lv"; find src -name '*.c' | while read -r f;do
    cc -O0 -c "$f" -o "$work/${f//\//_}.o"
 done)
 ar rcs "$lib" "$work"/*.o
fi
sed -n '/^lv_display_t \*display;/,/^void panelInit()/p' SportingChance/Panel.h |sed '$d' > "$work/widget.h"
sed -n '/^class PanelCanvas/,/^JPEGDEC jpeg;/p' SportingChance/Visual.h |sed '$d' >> "$work/widget.h"
sed -n '/^  display = lv_display_create/,/lv_obj_add_event_cb(dashboard, pressed/p' SportingChance/Panel.h |sed '/touches = xQueueCreate/,/abort();/d; /pinMode/d; /digitalWrite/d' > "$work/registration.h"
c++ -std=c++17 -I"$work" -I"$lv" tests/touch.cpp "$lib" -lm -o "$work/check"
"$work/check"
