#!/usr/bin/env bash
# Usage: run_msdos_transport_limit_test.sh "<msdos-ioctl cflags>" "<msdos-f5 cflags>"
# The flags come from makefiles/targets.mk, so this checks what the targets ship.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
mkdir -p "$ROOT/build/tests"
status=0
for backend in ioctl f5; do
    if [ "$backend" = ioctl ]; then cflags="$1"; else cflags="$2"; fi
    out="$ROOT/build/tests/msdos_transport_limit_$backend"
    # shellcheck disable=SC2086
    gcc -std=c99 -Wall -Wextra -Werror $cflags \
        -I"$ROOT/tests/msdos_transport_stubs" -I"$ROOT/include" \
        "$ROOT/tests/msdos_transport_limit_test.c" \
        "$ROOT/src/platform/msdos/fn_transport_$backend.c" \
        "$ROOT/src/common/fn_read.c" "$ROOT/src/common/fn_rw.c" \
        "$ROOT/src/common/fn_state.c" "$ROOT/src/common/fn_packet_build_rw.c" \
        "$ROOT/src/common/fn_packet_parse_read.c" "$ROOT/src/common/fn_packet_parse_common.c" \
        "$ROOT/src/common/fn_packet_header.c" "$ROOT/src/common/fn_packet_checksum_packet.c" \
        "$ROOT/src/common/fn_packet_checksum.c" "$ROOT/src/common/fn_checksum_fold.c" -o "$out"
    echo "msdos-$backend ($cflags)"
    "$out" || status=1
done
exit $status
