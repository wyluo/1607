#!/bin/sh
# Host test of the power on pairing state machine. Not part of the firmware.
set -e
dir=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
gcc -Wall -Wextra -Werror -fsanitize=address,undefined -g -I"$dir/.." "$dir/test_power_on_pairing.c" -o "$out/t"
"$out/t"
