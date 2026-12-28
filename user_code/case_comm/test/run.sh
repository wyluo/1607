#!/bin/sh
# Host test of the charging case protocol. Not part of the firmware.
set -e
dir=$(cd "$(dirname "$0")" && pwd)
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
gcc -Wall -Wextra -Werror -fsanitize=address,undefined -g -I"$dir/.." \
    "$dir/test_case.c" "$dir/../xzx_case_proto.c" -o "$out/t"
"$out/t"
