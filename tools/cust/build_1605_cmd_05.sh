#!/bin/bash

# Thin wrapper of tools/build_audio_test.sh: forwards ALL arguments unchanged.
# The lib alias is managed by build_audio_test.sh itself (its LIB_ALIAS_best1605
# default is 1605_05; override with lib_alias=). The chip is positional, e.g:
#   ./tools/cust/build_1605_cmd_05.sh best1605
#   ./tools/cust/build_1605_cmd_05.sh best1605 dspcore=m55
#   ./tools/cust/build_1605_cmd_05.sh best1605 release

SH_DIRECTORY=$(cd "$(dirname "$0")" && pwd)
SDK_ROOT=$(cd "${SH_DIRECTORY}/../.." && pwd)

# build_audio_test.sh must be invoked from the repo root: its make commands
# and cd hifi are all relative to the current working directory
cd "${SDK_ROOT}" || exit 1

bash tools/build_audio_test.sh "$@"
