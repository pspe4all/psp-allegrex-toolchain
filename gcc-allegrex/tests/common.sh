#!/bin/bash
# tests/common.sh FOLDER [FIRST COUNT] : builds with GCC the tests of LLVM for the VFPU (FOLDER is llvm-allegrex/tests)
# into $PSP_GCC/out: the integers, the floats, the calls, each function __builtin_vfpu_ against its instruction, the common header, and COUNT random programs.
L=$(cd "${1:?the folder of the tests of LLVM}" && pwd) || exit 1
. "$(dirname "$0")/../env.sh"; W=$R/out/common; rm -rf $W; mkdir -p $W/tests $R/out/psp-include
cp -r $L/*.c $L/*.h $L/*.py $L/rt $W/tests; cp "$HERE/../psp-include/psp_vfpu.h" $R/out/psp-include; cd $W/tests
python3 generate_builtins.py "$HERE/tests/builtins.txt" > vfpu_builtins.c
for i in $(seq ${2:-1} $((${2:-1} + ${3:-10} - 1))); do python3 generate_vfpu.py $i > vfpu_random$i.c; done
export F="$FLAGS -ffreestanding -fno-strict-aliasing -fno-math-errno -ffp-contract=off -w -I." G=$(psp-gcc $FLAGS -print-libgcc-file-name)
psp-gcc $FLAGS -c -o start.o rt/start.S; for f in common psp; do psp-gcc $F -O1 -fno-builtin -fno-tree-loop-distribute-patterns -c -o $f.o rt/$f.c; done
gcc -O1 -w -c -o hcommon.o rt/common.c; gcc -O1 -w -c -o hhost.o rt/host.c
one () { # FILE NUMBER OPTIONS
  n=../../c$1$2; f=$1.c; cp $1.want $n.want  # run.py counts a program that is not built
  psp-gcc $F $3 -S -o $n.s $f && psp-as -march=allegrex -mabi=eabi -o $n.o $n.s && psp-ld -T rt/psp.ld --gc-sections -u _start -o $n.elf $n.o start.o common.o psp.o $G
}
host () { gcc -O1 -ffp-contract=off -fno-strict-aliasing -Wno-psabi -w -I. -o $1.host $1.c hcommon.o hhost.o -lm && ./$1.host > $1.want; }
export -f one host
T=$(ls vfpu*.c ints.c floats.c calls.c | sed 's/\.c$//')
echo "$T" | xargs -P$JOBS -I{} bash -c 'host {}'
for t in $T; do i=0; for o in "-O0 -mvfpu" "-O2 -mvfpu" "-Os -mvfpu -mvfpu-scalar"; do echo "one $t $i '$o'"; i=$((i+1)); done; done | xargs -P$JOBS -d '\n' -I{} bash -c '{}' 2>&1 | grep -m20 -iE "error|undefined"
