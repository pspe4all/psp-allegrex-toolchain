#!/bin/bash
# build.sh [STEP...] : sources, binutils, gcc, libgcc, libsupcxx; all of them by default.
# The archives must be in $PSP_GCC/dl: see README.md.
. "$(dirname "$0")/env.sh"; set -e
# Our changes: the address of the fork, the official version, and the commit that our tests have checked.
GCC_FORK="https://github.com/pspe4all/gcc.git 78d4ac73dd391005b895a6148cd9831e28e1208b c4324f61f20f6a1849cdf1f6fc0c921803e41c0f"
BINUTILS_FORK="https://github.com/pspe4all/binutils-gdb.git 815d9a14cbbb3b81843f7566222c87fb22e7255d 04cf1b67075106ade4c88ddefa2995d3c3cbb789"
STEPS=${*:-sources binutils gcc libgcc libsupcxx}

# changes FOLDER ADDRESS BASE COMMIT : the archives have files that Git has not (made by flex), so take only the difference.
changes () {
  local g="$R/$1.git"; rm -rf "$g"; git init -q --bare "$g"
  git -C "$g" fetch -q --depth 1 --filter=blob:none $2 $3 $4
  git -C "$g" remote add origin $2; git -C "$g" config remote.origin.promisor true
  git -C "$g" diff --no-renames $3 $4 -- ':!gdb' > "$R/$1.patch"
  patch -d "$R/src/$1" -p1 -f --no-backup-if-mismatch < "$R/$1.patch" > "$R/$1.log" || { cat "$R/$1.log"; return 1; }
}

sources () {
  mkdir -p "$R/src"; cd "$R/src"
  [ ! -e $GCC ] && [ ! -e $BINUTILS ] || { echo "$R/src already has sources, remove them first"; exit 1; }
  (cd "$R/dl" && sha512sum -c "$HERE/archives.sha512")
  tar xf ../dl/$BINUTILS.tar.xz --exclude='*/ld/testsuite/ld-*' --exclude='*/gas/testsuite/gas/*' &
  tar xf ../dl/$GCC.tar.xz --exclude="$GCC/gcc/testsuite/[a-rt-z]*" --exclude="$GCC/libstdc++-v3/testsuite/*_*" &
  for f in gmp-6.3.0.tar.bz2 mpfr-4.2.2.tar.bz2 mpc-1.3.1.tar.gz; do tar xf ../dl/$f; done
  wait
  for l in gmp-6.3.0 mpfr-4.2.2 mpc-1.3.1; do ln -sfn ../$l $GCC/${l%%-*}; done
  changes $GCC $GCC_FORK; changes $BINUTILS $BINUTILS_FORK
  # the changes touched the sources of generated files, which are up to date
  for d in $GCC $BINUTILS; do find $d \( -name aclocal.m4 -o -name Makefile.in -o -name configure -o -name config.in -o -name config.h.in \) -exec touch {} +; done
}

# --disable-initfini-array: the start of a program runs .ctors, so ld must not move them to .init_array.
binutils () {
  mkdir -p "$R/build/binutils"; cd "$R/build/binutils"
  [ -f Makefile ] || "$R/src/$BINUTILS/configure" --prefix="$P" --target=$T --disable-nls --disable-werror --disable-gdb \
    --disable-sim --disable-gprofng --disable-plugins --without-zstd --disable-initfini-array > conf.log 2>&1
  nice make -j$JOBS all-binutils all-gas all-ld all-gprof > make.log 2>&1
  make install-binutils install-gas install-ld install-gprof > install.log 2>&1
}

gcc () {
  mkdir -p "$R/build/gcc"; cd "$R/build/gcc"
  [ -f Makefile ] || "$R/src/$GCC/configure" --prefix="$P" --target=$T --enable-languages=c,c++ --without-headers --with-newlib \
    --disable-bootstrap --disable-nls --disable-shared --disable-threads --disable-libssp --disable-libgomp --disable-libatomic \
    --disable-libquadmath --disable-libstdcxx --disable-lto --disable-plugin --disable-multilib --without-isl --without-zstd \
    CFLAGS="${HOST_CFLAGS:--O1 -g0}" CXXFLAGS="${HOST_CFLAGS:--O1 -g0}" > conf.log 2>&1
  nice make -j$JOBS all-gcc > make.log 2>&1
  make install-gcc > install.log 2>&1
}

libgcc () {
  cd "$R/build/gcc"; nice make -j$JOBS all-target-libgcc > libgcc.log 2>&1; make install-target-libgcc >> libgcc.log 2>&1
}

# The part of libstdc++ that needs no system: exceptions and run-time types.
libsupcxx () {
  mkdir -p "$R/build/cxx"; cd "$R/build/cxx"; rm -f Makefile config.cache
  export ac_cv_func_fcntl=no ac_cv_func_strtof=no ac_cv_func_strtold=no gcc_cv_no_executables=yes
  local v="" f ok=
  # configure stops at each function that it cannot look for without a C library
  for n in $(seq 20); do
    if env $v CC=psp-gcc CXX=psp-g++ CPP="psp-gcc -E" CFLAGS="-O2 $FLAGS" CXXFLAGS="-O2 $FLAGS" \
      "$R/src/$GCC/libstdc++-v3/configure" -C --host=$T --build=$("$R/src/$GCC/config.guess") --prefix="$P" --disable-hosted-libstdcxx \
      --disable-shared --disable-multilib --disable-nls --disable-libstdcxx-verbose --with-newlib > conf.log 2>&1; then ok=1; break; fi
    f=$(tail -1 conf.log | sed -n 's/^checking for \([a-z_0-9]*\)\.\.\. .*/\1/p'); [ -n "$f" ] || break; v="$v ac_cv_func_$f=no"
  done
  [ -n "$ok" ] || { tail -5 conf.log; exit 1; }
  make -C include > make.log 2>&1
  nice make -j$JOBS -C libsupc++ CXXFLAGS="-O2 $FLAGS -ffreestanding" >> make.log 2>&1
  cp libsupc++/.libs/libsupc++.a "$P/$T/lib/"
}

for s in $STEPS; do echo "== $s"; time $s; done
