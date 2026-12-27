#!/bin/bash
# tests/errata.sh : assembles each line of errata.txt alone and shows what comes out; compare with errata.want
. "$(dirname "$0")/../env.sh"; cd "$HERE/tests"; t=$(mktemp -d)
while IFS= read -r l; do
  printf '.set noreorder\n%b\n' "$l" > $t/o.s
  m=$(psp-as -march=allegrex -mabi=eabi -o $t/o.o $t/o.s 2>&1 | grep -E 'Error|Warn' | head -1 | cut -d: -f3-)
  echo "[$l] ->${m:- $(psp-objdump -d $t/o.o | awk -F'\t' 'NF>2{printf "%s %s; ",$3,$4}')}"
done < errata.txt > $t/got
diff errata.want $t/got && echo "the assembler does what is expected"; e=$?; [ -z "$1" ] || cp $t/got "$1"; rm -r $t; exit $e
