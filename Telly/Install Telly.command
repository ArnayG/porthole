#!/bin/zsh
# Run from a complete Porthole checkout. Use a private venv shared with Porthole.
cd -- "${0:A:h:h}" || exit 1
set -eu
export PATH=/opt/homebrew/bin:/usr/local/bin:/usr/bin:/bin:/usr/sbin:/sbin
umask 077
runner=".local/flasher/bin/python"
if ! "$runner" -I -c 'import esptool,serial; assert esptool.__version__=="5.1.0"' 2>/dev/null; then
  host=""
  for cmd in python3.12 python3.13 python3.11 python3.10 python3; do
    if "$cmd" -c 'import sys;assert sys.version_info >= (3,10)' 2>/dev/null; then
      host=$cmd
      break
    fi
  done
  if [[ -z "$host" ]]; then
    echo "Install Python 3.12 from python.org, then reopen this file."
    return 1
  fi
  echo "Preparing Espressif tools locally. Internet is needed for this first setup."
  "$host" -m venv .local/flasher
  "$runner" -I -m pip install --disable-pip-version-check "esptool==5.1.0" "pyserial==3.5"
fi
"$runner" -I -B -u Telly/Source/tools/reinstall.py "$@" || { print "Installation stopped."; if [[ -t 0 && "$#" == 0 ]]; then read -r "?Press Return to close."; fi; exit 1; }
if [[ -t 0 && "$#" == 0 ]]; then read -r "?Press Return to close."; fi
exit 0
