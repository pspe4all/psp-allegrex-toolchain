#!/bin/bash
# tests/libc.sh NEWLIB SDK NAME [OPTIONS OF GCC...] : links libc.c with these libraries, into $PSP_GCC/out-libc, for libc.py.
# NEWLIB and SDK are the folders that have include and lib: $PSP_GCC/newlib/psp for that of newlib.sh, and pspsdk with pthread-embedded.
# FIXUP is the program psp-fixup-imports of pspsdk.
. "$(dirname "$0")/../env.sh"; set -e
N=$(cd "$1" && pwd) S=$(cd "$2" && pwd) n=$3; shift 3; O=$R/out-libc; mkdir -p "$O"
gcc -O1 -w -ffp-contract=off -fno-builtin -o "$O/host" "$HERE/tests/libc.c" -lm; "$O/host" > "$O/libc.want"; rm "$O/host"
psp-gcc $FLAGS -O1 -w -fno-builtin "$@" -isystem "$N/include" -isystem "$S/include" -c "$HERE/tests/libc.c" -o "$O/$n.o"
psp-gcc $FLAGS -o "$O/$n.elf" "$O/$n.o" -B"$S/lib/" -L"$N/lib" -L"$S/lib"
cd "$O"; ${FIXUP:-psp-fixup-imports} "$n.elf"  # a relative name: it may be a program of Windows
