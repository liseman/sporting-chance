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
device flash-id
backup="$work/original-$(date +%Y%m%d-%H%M%S).bin"
device read-flash 0 ALL "$backup"
test "$(wc -c < "$backup")" -ge 4194304 || { echo "Backup incomplete. Flash cancelled."; exit 1; }
echo "Private backup saved at $backup"
printf 'Confirm a standard 7-inch DIS08070H V3.x (not Advance). Type FLASH to overwrite the first 4 MiB on %s: ' "$port"
read -r answer
[ "$answer" = FLASH ] || exit 0
device --after no-reset write-flash 0x0 "$image"
device verify-flash 0x0 "$image"
echo "Verified. Press RESET if necessary. Join Sporting Chance on your phone."
