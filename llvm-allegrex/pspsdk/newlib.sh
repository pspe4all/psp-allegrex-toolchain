# Build newlib with the Clang for Windows, from WSL: newlib.sh folder [jobs], where the folder is that of PSP_LLVM, seen from WSL
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$1; libs=$root/libs; jobs=${2:-12}
mkdir -p $libs/wrap $libs/build-newlib
for tool in gcc as ar ranlib nm strip objcopy objdump readelf; do
    { echo '#!/usr/bin/env python3'; echo "ROOT = '$root/build/bin/'"; cat $here/tool.py; } | tr -d '\r' > $libs/wrap/psp-$tool
    chmod +x $libs/wrap/psp-$tool
    export $(echo $tool | tr a-z A-Z)_FOR_TARGET=psp-$tool
done
export PATH=$libs/wrap:/usr/bin:/bin MAKEINFO=true CC_FOR_TARGET=psp-gcc CFLAGS_FOR_TARGET="-O2 -g0 -Wno-implicit-function-declaration"
unset GCC_FOR_TARGET
cd $libs/build-newlib
# The options are those of pspdev. Reading the dependencies through WSL takes minutes: do without.
[ -f Makefile ] || ../newlib/configure --prefix=$libs/install --target=psp --disable-libgloss --disable-dependency-tracking --enable-newlib-retargetable-locking \
    --enable-newlib-multithread --enable-newlib-io-c99-formats --enable-newlib-iconv \
    --enable-newlib-iconv-encodings=us_ascii,utf8,utf16,utf_16be,utf_16le,ucs_2,ucs_2be,ucs_2le,ucs_2_internal,ucs_4_internal,iso_8859_1 \
    > configure.txt 2>&1 || { tail -20 configure.txt; exit 1; }
# make does not know that the compiler has changed.
[ $root/build/bin/clang.exe -nt built ] && find . \( -name "*.o" -o -name "*.a" \) -delete
{ make -j $jobs all-target-newlib && make install-target-newlib; } > make.txt 2>&1 || { grep -E 'error:|\*\*\*' make.txt | head -40; exit 1; }
touch built; echo "newlib: done"
