#!/bin/bash
# Run from Terminal with bash install-mac.sh
set -euo pipefail
cd "$(dirname "$0")"
image=firmware/SportingChance.bin
[ -r "$image" ] || { echo "Missing $image. Unzip the full project first."; exit 1; }
shasum -a 256 -c firmware/SHA256SUMS
command -v python3 >/dev/null || { echo "Install Python 3.10+ first.";exit 1; }
python3 -c 'import sys;sys.exit(sys.version_info < (3,10))' || { echo "Python 3.10 or newer is required.";exit 1; }
work="$HOME/Library/Application Support/SportingChance"
mkdir -p "$work"
chmod 700 "$work"
if [ ! -x "$work/venv/bin/esptool" ]; then
  python3 -m venv "$work/venv"
  "$work/venv/bin/python" -m pip install 'esptool>=5,<6'
fi
tool="$work/venv/bin/esptool"
shopt -s nullglob
ports=(/dev/cu.usb* /dev/cu.wch* /dev/cu.SLAB*)
if [ "${#ports[@]}" -eq 0 ]; then
 echo "No serial adapter found. Check the USB-C data cable, board power and USB driver."
 exit 1
fi
if [ "$#" -gt 1 ]; then echo "Expected at most one mode."; exit 1; fi
case "${1:-}" in
  rom-update) echo "App-only ROM update. Selecting the port starts writing without a backup." ;;
  update) echo "App-only update. Selecting the port starts the backup and automatic update." ;;
  console) ;;
  "") echo "Full install. Selecting the port starts a backup, then replaces the first 4 MiB including settings." ;;
  *) echo "Expected update, rom-update, console, or no arguments."; exit 1 ;;
esac
echo "Choose the CrowPanel USB serial adapter. Unplug other boards first."
port=""
select port in "${ports[@]}"; do
  if [ -n "$port" ]; then break; fi
done
[ -n "$port" ] || exit 1
baud=${SC_BAUD:-115200}
case "$baud" in 57600|115200|230400|460800) ;; *) echo "Unsupported SC_BAUD"; exit 1;; esac
device(){
  echo "Stage: $1 ($baud baud)"
  "$tool" --chip esp32s3 --port "$port" --baud "$baud" "$@"
}
if [ "${1:-}" = console ]; then
  echo "Send w for temporary phone setup, s for on-screen setup. Exit with Ctrl-]."
  exec "$work/venv/bin/python" -m serial.tools.miniterm "$port" 115200
fi
if [ "${1:-}" = rom-update ]; then
  # Only for the existing Sporting Chance 0x10000 app layout.
  patch=$(mktemp "$work/app.XXXXXX")
  trap 'rm -f "$patch"' EXIT
  dd if="$image" of="$patch" bs=65536 skip=1 count=48
  test "$(wc -c < "$patch")" -eq 3145728 || exit 1
  echo "ROM-only update for an existing Sporting Chance installation."
  echo "No backup or device layout check. Only app0 will be written."
  device --no-stub write-flash 0x10000 "$patch"
  echo "ROM update completed. Press RESET with BOOT released if necessary."
  exit 0
fi
device flash-id
backup="$work/original-$(date +%Y%m%d-%H%M%S).bin"
echo "Reading the entire flash can take several minutes. Keep USB connected."
device read-flash 0 ALL "$backup.partial"
test "$(wc -c < "$backup.partial")" -ge 4194304 || { echo "Backup incomplete. Flash cancelled."; exit 1; }
mv "$backup.partial" "$backup"
echo "Private backup saved at $backup"
offset=0x0
if [ "${1:-}" = update ]; then
  patch=$(mktemp "$work/app.XXXXXX")
  trap 'rm -f "$patch"' EXIT
  python3 tools/extract_update.py "$backup" "$image" "$patch"
  if python3 - "$backup" "$patch" <<'PYTHON'
import sys
from pathlib import Path
old, patch = map(Path, sys.argv[1:])
sys.exit(0 if old.read_bytes()[0x10000:0x310000] == patch.read_bytes() else 1)
PYTHON
  then
    echo "Already installed. Application verified against the device backup. No write needed."
    exit 0
  fi
  image="$patch"
  offset=0x10000
  echo "App-only update. Wi-Fi and settings stay in NVS."
fi
echo "Writing firmware. Keep USB connected until verification finishes."
device --after no-reset write-flash "$offset" "$image"
device verify-flash "$offset" "$image"
echo "Verified. Press RESET if necessary. The display reports touch status during startup."
