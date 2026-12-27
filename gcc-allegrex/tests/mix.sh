#!/bin/bash
# tests/mix.sh FIRST COUNT : the halves made by GCC, linked to those of LLVM; see mix-llvm.sh
. "$(dirname "$0")/../env.sh"; cd "$HERE/tests"; O=$R/out
F="$FLAGS -ffreestanding -w -I. -mvfpu -fno-exceptions -fno-rtti -fno-asynchronous-unwind-tables"
[ -f $O/lib.o ] || { psp-as -march=allegrex -mabi=eabi -o $O/crt0.o crt0.S; psp-gcc $F -O1 -std=gnu17 -fno-builtin -fno-tree-loop-distribute-patterns -c -o $O/lib.o lib.c; }
one () {
  o=(-O0 -O1 -O2 "-O2 -mvfpu-preserved" "-O2 -mvfpu-scalar"); n=$O/x$1
  g++ -w -O1 -I. -Wno-psabi -ffp-contract=off -o $n.host $n.want.cc host.cc && { $n.host; echo END; } > $n.want; rm -f $n.host
  psp-g++ $F ${o[$(($1 % 5))]} -S -o $n.s $n.g.cc && psp-as -march=allegrex -mabi=eabi -o $n.o $n.s && psp-ld -T link.ld -o $n.elf $O/crt0.o $n.o $n.c.o $O/lib.o $(psp-gcc $FLAGS -print-libgcc-file-name) || rm -f $n.elf
}
export -f one; export O F FLAGS; seq $1 $(($1 + $2 - 1)) | xargs -P$JOBS -I{} bash -c 'one {}'
