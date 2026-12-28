#!/bin/zsh
cd -- "${0:A:h}" || exit 1
/bin/zsh scripts/install.zsh --restore "$@"
result=$?
if [[ -t 0 && "$#" == 0 ]]; then read -r "?Press Return to close."; fi
exit $result
