#!/bin/sh
# Host test of the cap sensor SPP protocol and of the wear detection changes. Not part of the firmware.
set -e
dir=$(cd "$(dirname "$0")" && pwd)
root="$dir/../../.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
gcc -Wall -Wextra -Werror -fsanitize=address,undefined -g -I"$dir/.." "$dir/test_capsensor_spp.c" -o "$out/protocol"
"$out/protocol"
# The real BES wear detection with the board config. -w: BES warnings
gcc -w -fsanitize=address,undefined -g -DXZX_CODE -DCAPSENSOR_SPP_SERVER -DCAPSENSOR_WEAR -DCHIP_CAPSENSOR_VER=2 \
    -I"$dir/stub" -I"$dir/.." -I"$root/config/best1607_ibrt" -I"$root/platform/drivers/capsensor" \
    -I"$root/services/capsensor/capsensor_algorithm" "$dir/test_capsensor_wear.c" -lm -o "$out/wear"
"$out/wear"
