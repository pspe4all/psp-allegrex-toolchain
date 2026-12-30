#!/bin/bash
# tests/threads.sh NEWLIB SDK EMULATOR [FOLDER] : checks what threads.sh of the folder above gives to programs with several threads
# (__thread, C++ exceptions, static variables), in the emulator (a program of Windows, under WSL). FOLDER must be on a disk that Windows sees.
# PTHREAD is the folder of the headers of pthread-embedded, when they are not in those of NEWLIB.
. "$(dirname "$0")/../env.sh"
N=$(cd "$1" && pwd) S=$(cd "$2" && pwd) E=$(realpath "$3"); O=${4:-$R/out-threads}; rm -rf "$O"; mkdir -p "$O"; cd "$O"
FIX=$(realpath "${FIXUP:-$(command -v psp-fixup-imports)}"); C=$HERE/../llvm-allegrex/tests/threads/tls.c D=$HERE/tests/threads
export N S E O FIX C D FLAGS PTHREAD=${PTHREAD:+$(cd "$PTHREAD" && pwd)}
one () { # NAME WANTED SOURCE OPTIONS...
  local n=$1 want=$2 c=$3; shift 3
  psp-gcc $FLAGS -Wall "$@" ${PTHREAD:+-isystem "$PTHREAD"} -isystem "$N/include" -isystem "$S/include" -c "$c" -o $n.o > $n.log 2>&1 &&
  psp-gcc $FLAGS -o $n.elf $n.o $(grep -q __wrap_malloc "$c" && echo -Wl,--wrap=malloc) -lsupc++ -B"$S/lib/" -L"$N/lib" -L"$S/lib" >> $n.log 2>&1 && "$FIX" $n.elf || { echo "WRONG $n not built: $(grep -m3 error $n.log)"; return; }
  for m in none slow; do
    local got=$(timeout 60 "$E" --use-interpreter=$m --test-prx="$(wslpath -m "$PWD/$n.elf")" --ms0="$(wslpath -m "$PWD")" < /dev/null 2> /dev/null | tr -d '\r')
    case "$got" in *"$want passed, 0 failed"*) echo "ok $n $m: $(tail -1 <<< "$got")";; *) echo "WRONG $n $m: $(tail -5 <<< "$got")";; esac
  done
}
export -f one
{ for o in O0 O2 O3; do echo "c$o 328 $C -$o"; echo "vfpu$o 328 $C -$o -mvfpu"; echo "cxx$o 14 $D/cxx.cc -$o -mvfpu"; echo "throw$o 74 $D/throw.cc -$o -mvfpu"; done; } | xargs -P 6 -L 1 bash -c 'one "$@"' _ | tee result.txt
bad=$(grep -c WRONG result.txt); echo "$bad wrong"; exit $((bad > 0))
