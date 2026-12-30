#!/bin/bash
# threads.sh NEWLIB SDK : makes libgcc.a and libsupc++.a right for programs with several threads. NEWLIB and SDK are the folders that
# have include and lib, as for tests/libc.sh. To be run again after each build of GCC: these two are built before the libraries of the
# PSP, so without threads. After it, a program with __thread variables or C++ exceptions needs libpspuser and a C library.
. "$(dirname "$0")/env.sh"; set -e
N=$(cd "$1" && pwd) S=$(cd "$2" && pwd); B=$(mktemp -d); trap 'rm -rf "$B"' EXIT; cd "$B"
W=$HERE/threads G=$R/src/$GCC C=$R/build/cxx/include L=$(psp-gcc -print-libgcc-file-name) X=$P/$T/lib/libsupc++.a

# Each thread has its own __thread variables: our emutls.c takes the place of that of GCC, where all share them.
psp-gcc $FLAGS -O2 -Wall -Wno-builtin-declaration-mismatch -isystem "$N/include" -isystem "$S/include" -c "$HERE/../llvm-allegrex/pspsdk/emutls.c" &
# The tables of exceptions are sorted when they are first used: a lock keeps the other threads away.
for f in unwind-dw2 unwind-dw2-fde; do
  psp-gcc $FLAGS -O2 -mno-gpopt -DIN_GCC -DCROSS_DIRECTORY_STRUCTURE -DIN_LIBGCC2 -fbuilding-libgcc -fno-stack-protector -Dinhibit_libc -fexceptions \
    -I"$W/bits" -I"$R/build/gcc/$T/libgcc" -I"$R/build/gcc/gcc" -I"$G/libgcc" -I"$G/gcc" -I"$G/include" -c "$G/libgcc/$f.c" -fvisibility=hidden -DHIDE_EXPORTS &
done
# The exception that each thread handles, the memory of exceptions, and the static variables of functions.
for f in eh_globals eh_alloc eh_terminate new_handler guard; do
  psp-g++ $FLAGS -O2 -ffreestanding -nostdinc++ -D_GLIBCXX_HAVE_TLS=1 -I"$W" -I"$C/$T" -I"$C" -I"$G/libstdc++-v3/libsupc++" -c "$G/libstdc++-v3/libsupc++/$f.cc" &
done
psp-g++ $FLAGS -O2 -Wall -fno-exceptions -isystem "$N/include" -c "$W/atexit_thread.cc" &
for j in $(jobs -p); do wait $j; done

psp-ar r "$L" emutls.o unwind-dw2.o unwind-dw2-fde.o
psp-ar r "$X" eh_globals.o eh_alloc.o eh_terminate.o new_handler.o guard.o atexit_thread.o
