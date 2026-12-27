# Sourced by the other scripts. PSP_GCC is the folder of the sources and builds:
# it needs about 6 GB and must be outside the repository.
export HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
export R=${PSP_GCC:?set PSP_GCC to a folder for the sources and the builds} JOBS=${JOBS:-8}
export P=${PREFIX:-$R/install} T=psp GCC=gcc-16.2.0 BINUTILS=binutils-2.44
OWN=
# flex, bison and m4 can be unpacked in $R/tools/host instead of being installed
if [ -d "$R/tools/host/usr/bin" ]; then
  export M4=$R/tools/host/usr/bin/m4 BISON_PKGDATADIR=$R/tools/host/usr/share/bison
  OWN=:$R/tools/host/usr/bin
fi
# without texinfo, a small program stands in for makeinfo, and the manuals are empty
command -v makeinfo > /dev/null || OWN=$OWN:$HERE/no-texinfo
# in WSL, configure must not find the programs of Windows
export PATH=$P/bin:$(printf %s "$PATH" | tr : '\n' | grep -v '^/mnt/' | paste -sd:)$OWN
export FLAGS="-march=allegrex -mabi=eabi -msingle-float -G0"
