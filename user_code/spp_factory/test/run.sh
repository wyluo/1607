#!/bin/sh
# Host test of the protocol layer, uses every example frame of docs/tw24/tw24_spp.md. Not part of the firmware.
# Usage: user_code/spp_factory/test/run.sh [path of tw24_spp.md]
set -e
dir=$(cd "$(dirname "$0")" && pwd)
doc=${1:-$dir/../../../../docs/tw24/tw24_spp.md}
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
gcc -Wall -Wextra -Wno-unused-parameter -Werror -fsanitize=address,undefined -g -DXZX_SPP_FACTORY \
    -I"$dir/.." "$dir/test_uspp.c" "$dir/../uspp_frame.c" "$dir/../uspp_cmd.c" "$dir/../xzx_cap_test.c" -o "$out/t"
"$out/t" "$doc"
