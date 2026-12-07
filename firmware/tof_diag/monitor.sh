#!/usr/bin/env bash
# Double-click to open the ToF serial monitor. Optional: ./monitor.sh COM6
cd "$(dirname "${BASH_SOURCE[0]//\\//}")" || exit 1
py="$(cygpath -u "$LOCALAPPDATA")/Programs/Python/Python313/python.exe"
if [ ! -x "$py" ]; then
  echo "Python 3.13 not found at $py"
  read -rp "Press Enter to close."
  exit 1
fi
trap ':' INT
"$py" -u monitor.py "$@"
echo
read -rp "Monitor stopped. Press Enter to close."
