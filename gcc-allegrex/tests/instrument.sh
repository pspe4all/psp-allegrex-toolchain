#!/bin/bash
# tests/instrument.sh NEWLIB SDK EMULATOR [FOLDER] : checks what instrument.sh of the folder above has built, by running programs
# in the emulator (a program of Windows, under WSL). FOLDER must be on a disk that Windows sees.
. "$(dirname "$0")/../env.sh"
N=$(cd "$1" && pwd) S=$(cd "$2" && pwd) E=$(realpath "$3"); O=${4:-$R/out-instrument}; rm -rf "$O"; mkdir -p "$O"; cd "$O"
D=$HERE/tests/instrument; I="$FLAGS -mvfpu -O2 -isystem $N/include -isystem $S/include"; FIX=$(realpath "${FIXUP:-$(command -v psp-fixup-imports)}")
fail () { echo "WRONG $*"; }
# make NAME SOURCE OPTIONS...
make1 () { local n=$1 s=$2; shift 2; psp-g++ $I "$@" -c "$D/$s.cc" -o $n.o && psp-gcc $FLAGS "$@" -o $n.elf $n.o -B"$S/lib/" -L"$N/lib" -L"$S/lib" -lpspinstr -lsupc++ $LIBS > $n.log 2>&1 && "$FIX" $n.elf || { fail "$n not built"; head -5 $n.log 2> /dev/null; }; }
# run NAME [MODE] : its output, and the files it writes in NAME.ms
run () { mkdir -p $1.ms; timeout 60 "$E" --use-interpreter=${2:-none} --test-prx="$(wslpath -m "$PWD/$1.elf")" --ms0="$(wslpath -m "$PWD/$1.ms")" < /dev/null 2> /dev/null | tr -d '\r'; }

part_lines () {
echo "== the lines executed, and -fprofile-use"
make1 plain cover; make1 cover cover -fprofile-generate; mv cover.o gen.o
want=$(run plain); got=$(run cover); echo "$want"; [ -n "$want" ] && [ "$got" = "$want" ] || fail "cover: $got"
[ "$(run cover slow)" = "$want" ] || fail "cover with the interpreter"
psp-gcov-tool merge-stream cover.ms/gcov.bin && [ -s cover.gcda ] || fail "no cover.gcda"
psp-g++ $I -fprofile-use -Wno-error=coverage-mismatch -Wmissing-profile -fopt-info-optimized=opt.txt -c "$D/cover.cc" -o cover.o 2> use.log; cat use.log | grep -i 'profile\|mismatch' && fail "the profile does not fit"
psp-gcc $FLAGS -o used.elf cover.o -B"$S/lib/" -L"$N/lib" -L"$S/lib" -lsupc++ && "$FIX" used.elf; [ "$(run used)" = "$want" ] || fail "used: $(run used)"
grep -c 'ndirect call\|value\|ivision\|olyno' opt.txt
make1 lines cover --coverage -O0; [ "$(run lines)" = "$want" ] || fail "lines"
psp-gcov-tool merge-stream lines.ms/gcov.bin && psp-gcov lines.o > gcov.log; grep -E '// (0|100|900)$' cover.cc.gcov
sed -n 's/^ *\([0-9#]*\):.*\/\/ \([0-9]*\)$/\1 \2/p' cover.cc.gcov | sed 's/^#####/0/' | while read a b; do [ $a = $b ] || echo "WRONG count $a, not $b"; done 

}

part_times () {
echo "== the time of the functions"
make1 none times; want=$(run none); echo "$want"
make1 times times -finstrument-functions -finstrument-functions-exclude-file-list=include; [ "$(run times slow)" = "$want" ] || fail "times: $(run times slow)"
python3 "$HERE/instrument/report.py" times.elf times times.ms/times.txt | tee times.out; for x in "1 leaves()" "4 small()" "5 again(int)" "6 wait(int)" "1 main"; do awk -v n="${x%% *}" -v f="${x#* }" '$1==n && index($0, f) {ok=1} END {exit !ok}' times.out || fail "times: not $x"; done
make1 pg times -pg -fno-optimize-sibling-calls -DPG; [ "$(run pg)" = "$want" ] || fail "pg: $(run pg)"
psp-gprof -bp pg.elf pg.ms/gmon.out | head -18 | tee gprof.out; for x in "4 small()" "6 wait(int)" "1 large()"; do grep -Eq " ${x%% *} .* $(sed "s/[()]/\\\\&/g" <<< "${x#* }")" gprof.out || fail "gprof: not $x"; done
# The times of gprof are not checked: in the emulator, the timer of pspsdk only runs while the program waits.

}

one () { # NAME CASE OPTIONS
  local n=$1 c=$2 w g; shift 2; make1 $n errors -DCASE=$c "$@"; g=$(run $n); echo "$g" > $n.txt; w=$(sed -n "s|.*case $c:.*// \(.*\)|\1|p" "$D/errors.cc")
  if [ $c = 0 ]; then [ "$g" = "end 1" ] || echo "WRONG $n: $g"; return; fi
  [ $(grep -c . <<< "$g") -le 3 ] || echo "WRONG $n: several messages: $g"
  IFS=, read -ra parts <<< "$w"; for x in "${parts[@]}"; do grep -qF -- "${x# }" <<< "$g" || echo "WRONG $n: wanted '${x# }', got: $g"; done; [ $c = 30 ] || grep -q '^end' <<< "$g" || echo "WRONG $n does not end"
}
part_errors () {
echo "== the errors"
export -f one make1 run fail; export D I S N FIX E FLAGS
{ for c in $(seq 0 10); do echo a$c $c -g1 @$HERE/instrument/address.opt; done; for c in 0 $(seq 20 25); do echo u$c $c -fsanitize=undefined -fsanitize=float-cast-overflow; done; for c in 0 30; do echo s$c $c -fstack-protector-all; done
  echo all0 0 -fsanitize=undefined @$HERE/instrument/address.opt; echo O0 0 -O0 @$HERE/instrument/address.opt; echo O3 0 -O3 -mvfpu-scalar -fsanitize=undefined @$HERE/instrument/address.opt; } | xargs -P 6 -L 1 bash -c 'one "$@"' _
 cat a[1-9].txt a10.txt u2*.txt s30.txt | grep -v '^end'; python3 "$HERE/instrument/report.py" a2.elf where a2.txt | head -1
}

# The three parts do not depend on each other.
for p in lines times errors; do part_$p > part_$p.txt 2>&1 & done; wait
cat part_lines.txt part_times.txt part_errors.txt; bad=$(cat part_*.txt | grep -c WRONG); echo "$bad wrong"; exit $((bad > 0))
