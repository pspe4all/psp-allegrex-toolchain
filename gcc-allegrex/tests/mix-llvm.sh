#!/bin/bash
# tests/mix-llvm.sh CLANG FOLDER FIRST COUNT : on Windows, the halves of the programs of mix.py made by LLVM, into FOLDER ($PSP_GCC/out)
cd "$(dirname "$0")"; C=$1; O=$2; export C O; mkdir -p "$O"
one () {
  o=(-O0 -O2 -Os -O1); python gen.py $1 > "$O/x$1.want.cc"; python mix.py $1 "$O/x$1.g.cc" "$O/x$1.c.cc"
  "$C" --target=mipsallegrexel-sony-psp -mvfpu -G0 -ffreestanding -fno-pic -fno-exceptions -fno-rtti -ffp-contract=off -fno-math-errno -w -I. ${o[$(($1 % 4))]} -c "$O/x$1.c.cc" -o "$O/x$1.c.o"
}
export -f one; seq $3 $(($3 + $4 - 1)) | xargs -P6 -I{} bash -c 'one {}'
