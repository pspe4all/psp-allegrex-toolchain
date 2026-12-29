#!/bin/bash
# instrument.sh NEWLIB SDK : what GCC needs to measure and to check a program: libgcov complete, and libpspinstr.a.
# NEWLIB and SDK are the folders that have include and lib, as for tests/libc.sh. See instrument/README.md.
. "$(dirname "$0")/env.sh"; set -e
N=$(cd "$1" && pwd) S=$(cd "$2" && pwd); L=$(dirname "$(psp-gcc -print-libgcc-file-name)"); B=${BUILD:-$R/build/instrument}; rm -rf "$B"; mkdir -p "$B"; cd "$B"
I="-isystem $N/include -isystem $S/include"; G=$R/src/$GCC

# libgcc was built before the C library, so libgcov.a has not the functions that count values.
for f in interval pow2 topn_values average ior indirect_call time; do
  n=_gcov_${f}_profiler; [ $f != indirect_call ] || n=${n}_v4
  psp-gcc $FLAGS -O2 -DIN_GCC -DCROSS_DIRECTORY_STRUCTURE -DIN_LIBGCC2 -fbuilding-libgcc -DL$n $I -I"$R/build/gcc/$T/libgcc" -I"$R/build/gcc/gcc" -I"$G/libgcc" -I"$G/gcc" -I"$G/include" \
    -c "$G/libgcc/libgcov-profiler.c" -o $n.o &
done; wait
psp-ar rcs "$L/libgcov.a" _gcov_*.o

for f in common coverage times stack undefined address mcount; do
  x=c; [ $f != mcount ] || x=S
  psp-gcc $FLAGS -O2 -Wall -fno-builtin $I -c "$HERE/instrument/$f.$x" -o $f.o &
done; wait
rm -f libpspinstr.a; psp-ar rcs libpspinstr.a common.o coverage.o times.o stack.o undefined.o address.o mcount.o
cp libpspinstr.a "$P/$T/lib/"; cp libpspinstr.a "$P/$T/lib/libubsan.a"  # the name that -fsanitize=undefined links
cp "$HERE/instrument/psp_instrument.h" "$P/$T/include/" 2>/dev/null || { mkdir -p "$P/$T/include"; cp "$HERE/instrument/psp_instrument.h" "$P/$T/include/"; }
psp-nm -g "$L/libgcov.a" 2>/dev/null | grep -c ' T .*profiler'
