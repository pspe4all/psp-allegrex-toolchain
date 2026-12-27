#!/bin/bash
# newlib.sh SOURCES [OPTIONS OF GCC...] : builds newlib with our GCC, into $PSP_GCC/newlib/psp.
# SOURCES is the branch allegrex-v4.6.0 of github.com/pspdev/newlib. BUILD changes the folder of the build: one on the disk of Linux is much faster.
. "$(dirname "$0")/env.sh"; set -e
S=$(cd "$1" && pwd); shift; B=${BUILD:-$R/build/newlib}; mkdir -p "$B"; cd "$B"
export CFLAGS_FOR_TARGET="-O2 -g0 $FLAGS $*" MAKEINFO=true
# The options are those of pspdev.
[ -f Makefile ] || "$S/configure" --prefix="$R/newlib" --target=$T --disable-libgloss --disable-dependency-tracking \
  --enable-newlib-retargetable-locking --enable-newlib-multithread --enable-newlib-io-c99-formats --enable-newlib-iconv \
  --enable-newlib-iconv-encodings=us_ascii,utf8,utf16,utf_16be,utf_16le,ucs_2,ucs_2be,ucs_2le,ucs_2_internal,ucs_4_internal,iso_8859_1 > conf.log 2>&1 || { tail conf.log; exit 1; }
{ nice make -j$JOBS all-target-newlib && make install-target-newlib; } > make.log 2>&1 || { grep -E 'rror' make.log | head -20; exit 1; }
ls -la "$R/newlib/$T/lib"
