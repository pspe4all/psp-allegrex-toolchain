#!/bin/bash
# tests/build.sh [FIRST [COUNT]] : builds the test programs into $PSP_GCC/out.
# Then run run.py on them. COUNT random programs (8) from number FIRST (1000) for each set of options.
. "$(dirname "$0")/../env.sh"; cd "$HERE/tests"; export O=$R/out; mkdir -p "$O"; rm -f "$O"/*.elf "$O"/*.want "$O"/*.err
export F="$FLAGS -ffreestanding -w -I. -I../../psp-include" LIBGCC=$(psp-gcc $FLAGS -print-libgcc-file-name)
AS="psp-as -march=allegrex -mabi=eabi"; export AS
$AS -o $O/crt0.o crt0.S
for f in lib ehrt; do psp-gcc $F -O1 -std=gnu17 -fno-builtin -fno-tree-loop-distribute-patterns -c -o $O/$f.o $f.c; done

# prog NAME FILE OPTIONS... ; EH: more objects and libraries
prog () {
  local n=$O/$1 f=$2; shift 2
  { psp-g++ $F -fno-asynchronous-unwind-tables -fno-exceptions -fno-rtti "$@" -S -o $n.s $f && $AS -o $n.o $n.s &&
    psp-ld -T link.ld -o $n.elf $O/crt0.o $n.o $O/lib.o --start-group $EH $LIBGCC --end-group; } > $n.err 2>&1 || { rm -f $n.elf; echo "$(basename $n) [$*]: $(grep -m2 -iE 'error|undefined' $n.err)"; }
}
random () { # GENERATOR NUMBER OPTIONS... : the same program for this computer gives the result to expect
  local i=$2 g=$1; shift 2; case $g in gen_rows.py) i=w$i;; gen_lanes.py) i=l$i;; esac; python3 $g ${i#[lw]} > $O/r$i.cc
  g++ -w -O1 -I. -Wno-psabi -ffp-contract=off -o $O/r$i.host $O/r$i.cc host.cc && { $O/r$i.host; echo END; } > $O/r$i.want
  rm -f $O/r$i.host; prog r$i $O/r$i.cc "$@"
}
export -f prog random
g++ -w -O1 -I. -o $O/builtins.host builtins.cc host.cc && { $O/builtins.host; echo END; } > $O/builtins.txt; rm -f $O/builtins.host
g++ -w -O1 -I. -Wno-psabi -ffp-contract=off -o $O/lanes.host lanes.cc host.cc && { $O/lanes.host; echo END; } > $O/lanes.txt; rm -f $O/lanes.host
g++ -w -O1 -I. -Wno-psabi -ffp-contract=off -o $O/between.host between.cc host.cc && { $O/between.host; echo END; } > $O/between.txt; rm -f $O/between.host
g++ -w -O1 -I. -Wno-psabi -ffp-contract=off -o $O/words.host words.cc host.cc && { $O/words.host; echo END; } > $O/words.txt; rm -f $O/words.host
J=${TEST_JOBS:-$JOBS}
{
  i=0; for o in "-O0 -mvfpu" "-O2 -mvfpu" "-O3 -mvfpu -mvfpu-scalar" "-O2 -mvfpu -mvfpu-preserved" "-Os -mvfpu-scalar -mvfpu-regs=m0-m4 -DKEPT=16"; do
    for f in special abi asm; do echo "prog $f$i $f.cc $o"; done; i=$((i+1)); done
  i=0; for o in "-O0 -mvfpu" "-O2 -mvfpu" "-O3 -mvfpu -mvfpu-scalar -ffast-math"; do echo "prog hdr$i hdr.cc $o"; echo "prog control$i control.cc $o"; echo "prog bits$i bits.cc $o"; i=$((i+1)); done
  i=0; for o in -O0 -O1 -O2 "-O2 -mvfpu"; do echo "prog byref$i byref.cc $o"; i=$((i+1)); done
  i=0; for o in "-O0 -mvfpu" "-O2 -mvfpu" "-O2 -mvfpu -mvfpu-preserved" "-O2 -mvfpu-scalar"; do
    echo "EH='$O/ehrt.o -lsupc++ -L$P/$T/lib' prog eh$i eh.cc -fexceptions -frtti $o"; i=$((i+1)); done
  i=0; for o in "-O0" "-O2" "-O2 -mvfpu -mvfpu-scalar"; do echo "prog builtins$i builtins.cc $o"; cp $O/builtins.txt $O/builtins$i.want; i=$((i+1)); done
  i=0; for o in -O0 -O1 -O2 "-O3 -mvfpu-preserved" "-Os -mvfpu-regs=m0-m4"; do echo "prog lanes$i lanes.cc -mvfpu $o"; cp $O/lanes.txt $O/lanes$i.want; i=$((i+1)); done
  i=0; for o in -O0 -O1 -O2 -O3 "-O2 -mvfpu-scalar" "-Os -mvfpu-scalar -mvfpu-regs=m0-m4" "-O2 -mvfpu-regs=m0-m4" "-O3 -mvfpu-preserved -funroll-loops"; do echo "prog between$i between.cc -mvfpu $o"; cp $O/between.txt $O/between$i.want; i=$((i+1)); done
  i=0; for o in -O0 -O1 -O2 -O3 "-O2 -mvfpu-scalar" "-Os -mvfpu-scalar -mvfpu-regs=m0-m4" "-O2 -mvfpu-regs=m0-m4" "-O3 -mvfpu-preserved -funroll-loops"; do echo "prog words$i words.cc -mvfpu $o"; cp $O/words.txt $O/words$i.want; i=$((i+1)); done
  a=${1:-1000}; n=${2:-8}
  while read -r o; do for i in $(seq $a $((a+n-1))); do echo "random gen.py $i $o"; echo "random gen_rows.py $i $o"; echo "random gen_lanes.py $i $o"; done; a=$((a+n)); done <<L
-O0 -mvfpu
-O1 -mvfpu
-O2 -mvfpu
-O3 -mvfpu -ffast-math -fsigned-zeros
-Os -mvfpu
-O2 -mvfpu -mvfpu-scalar
-O3 -mvfpu -mvfpu-scalar -funroll-loops
-O2 -mvfpu -mvfpu-preserved
-O2 -mvfpu -mvfpu-regs=m0-m4
-O2 -mvfpu -mvfpu-scalar -mvfpu-regs=m0-m4
-O2
-O2 -mvfpu -fno-omit-frame-pointer -fsched-pressure -frename-registers
-O2 -mvfpu -mvfpu-preserved -mvfpu-scalar -fipa-pta
-O2 -mvfpu -fno-tree-ter -fno-tree-forwprop -fno-dse
L
} | xargs -P$J -d '\n' -I{} bash -c '{}'
# structures passed between objects whose options are not the same
half () { psp-g++ $F -fno-asynchronous-unwind-tables -fno-exceptions -fno-rtti $3 -DHALF=$2 -S -o $O/half$1$2.s struct.cc && $AS -o $O/half$1$2.o $O/half$1$2.s; }
for h in 1 2; do half 0n $h "-O0"; half 2n $h "-O2"; half 0v $h "-O0 -mvfpu"; half 2v $h "-O2 -mvfpu"; done
for a in 0n 2n 0v 2v; do for b in 0n 2n 0v 2v; do psp-ld -T link.ld -o $O/struct$a$b.elf $O/crt0.o $O/half${a}1.o $O/half${b}2.o $O/lib.o $LIBGCC; cp $O/half${a}1.s $O/struct$a$b.s; done; done
# no instruction of the VFPU without the option
for f in look.cc byref.cc $(ls $O/r*.cc | tail -8); do psp-g++ $F -O2 -fno-exceptions -S -o $O/no.s $f && ! grep -HE '^\s+(v[a-z0-9]+\.|lv\.|sv\.|mtv|mfv|bv)' $O/no.s; done
# int32_t is int, as in the headers of the PSP, and int_fast8_t too: the names of the functions of C++ depend on it
a=$(echo 'void f (__INT32_TYPE__, __UINT32_TYPE__, __INT_LEAST32_TYPE__, __INTPTR_TYPE__, __SIZE_TYPE__, __INT_FAST8_TYPE__, __UINT_FAST16_TYPE__) {}' | psp-g++ $F -x c++ -S -o - - | grep '^_Z'); [ "$a" = "_Z1fijiijij:" ] || echo "int32_t: $a"
# the layout of structures does not depend on the option
for l in c c++; do for o in -mno-vfpu -mvfpu; do
  a=$(psp-gcc $F -x $l $o -S -o - align.c | sed -n '/^al:/,/^$/p' | awk '/word/{printf "%s ",$2}')
  [ "$a" = "16 32 48 80 16 16 16 16 16 64 16 16 " ] || echo "align.c [$l $o]: $a"
done; done
# the code of a few functions must not grow (a macro with a prefix, [...], is two instructions)
psp-g++ $F -O2 -mvfpu -fno-exceptions -S -o $O/count.s count.cc && awk '
  FNR == NR { if (match ($0, /[a-z_0-9]+ \(/) && match ($0, /\/\/ [0-9]+$/)) { n = $0; sub (/ \(.*/, "", n); sub (/.*[ *]/, "", n); most[n] = substr ($0, RSTART + 3) + 0 } next }
  /^[a-z_0-9]+:/ { f = $1; sub (/:/, "", f); seen[f] } /^\t[a-z]/ { count[f] += 1 + /\[/ }
  END { for (f in most) if (!(f in seen) || count[f] > most[f]) print "count.cc: " f " has " count[f] " instructions, not " most[f] }' count.cc $O/count.s
# the start of a program runs .ctors only
psp-ld --verbose | grep -q 'init_array.*\.ctors' && echo 'ld moves .ctors to .init_array: see --disable-initfini-array in build.sh'
# LLD wants the local symbols first
for f in $O/crt0.o $O/special1.o $O/special1.elf; do psp-readelf -sW $f | awk -v f=$f '$5 == "GLOBAL" || $5 == "WEAK" { g = 1 } $5 == "LOCAL" && g { print f ": a local symbol after a global one"; exit }'; done
echo "$(ls $O/*.elf | wc -l) programs"
