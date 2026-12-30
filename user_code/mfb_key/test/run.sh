#!/bin/sh
# Host test of the MFB key decisions. Not part of the firmware.
set -e
dir=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
gcc -Wall -Wextra -Werror -fsanitize=address,undefined -g -I"$dir/.." "$dir/test_mfb_key.c" -o "$out/t"
"$out/t"
