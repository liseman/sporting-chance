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
echo "Choose the CrowPanel USB serial adapter. Unplug other boards first."
select port in "${ports[@]}"; do
  if [ -n "$port" ]; then break; fi
done
device(){ "$tool" --chip esp32s3 --port "$port" --baud 460800 "$@"; }
if [ "${1:-}" = console ]; then
  echo "Send w for temporary phone setup, s for on-screen setup. Exit with Ctrl-]."
  exec "$work/venv/bin/python" -m serial.tools.miniterm "$port" 115200
fi
device flash-id
backup="$work/original-$(date +%Y%m%d-%H%M%S).bin"
device read-flash 0 ALL "$backup"
test "$(wc -c < "$backup")" -ge 4194304 || { echo "Backup incomplete. Flash cancelled."; exit 1; }
echo "Private backup saved at $backup"
offset=0x0
if [ "${1:-}" = update ]; then
  patch=$(mktemp "$work/app.XXXXXX")
  trap 'rm -f "$patch"' EXIT
  python3 tools/extract_update.py "$backup" "$image" "$patch"
  image="$patch"
  offset=0x10000
  echo "App-only update. Wi-Fi and settings stay in NVS."
elif [ "$#" -ne 0 ]; then
  echo "Expected update, console, or no arguments.";exit 1
else
  echo "Full install. The first 4 MiB including settings will be replaced."
fi
printf 'Confirm the standard DIS08070H V3.0 on %s. Type FLASH to continue: ' "$port"
read -r answer
[ "$answer" = FLASH ] || exit 0
device --after no-reset write-flash "$offset" "$image"
device verify-flash "$offset" "$image"
echo "Verified. Press RESET if necessary. The display reports touch status during startup."
