#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# (Gabare 0.10) The second core on this computer (tests/dualcore_test.c): a thread as core 1, the output bit for bit
# one core's, under ThreadSanitizer (any state two tracks share while they render is a race: the run stops there).
#   tests/run_dualcore_test.sh          TSAN=0: without the sanitizer (faster)
set -e
cd "$(dirname "$0")/.."
mkdir -p build/dualcore
SAN="-fsanitize=thread"
[ "${TSAN:-1}" = 0 ] && SAN=""
cc -O1 -g -Wall -Wno-unused-function -Wno-unused-parameter -DDINGHY_HOST -DAPP_VER="\"${APP_VER:-dev}\"" $SAN \
   -Ifirmware/src -Ifirmware/gen -o build/dualcore/dualcore_test tests/dualcore_test.c -lm -lpthread
NOASLR=""                                       # (ThreadSanitizer refuses the address layout of recent kernels: without it)
[ -n "$SAN" ] && command -v setarch >/dev/null 2>&1 && NOASLR="setarch $(uname -m) -R"
TSAN_OPTIONS="halt_on_error=1 abort_on_error=1" $NOASLR build/dualcore/dualcore_test
