# The tools of LLVM for Windows, called from WSL: /mnt/d/x becomes D:/x
import os, re, subprocess, sys
name=os.path.basename(sys.argv[0]).removeprefix('psp-')
t={'gcc':['clang.exe','--target=mipsallegrexel-sony-psp','-G0','-fno-pic'],'as':['clang.exe','--target=mipsallegrexel-sony-psp','-G0','-fno-pic','-c','-x','assembler'],
   'ar':['llvm-ar.exe'],'ranlib':['llvm-ar.exe','s'],'nm':['llvm-nm.exe'],'strip':['llvm-strip.exe'],'objcopy':['llvm-objcopy.exe'],'objdump':['llvm-objdump.exe'],'readelf':['llvm-readelf.exe']}[name]
f=lambda a: re.sub(r'/mnt/([a-z])/',lambda m:m[1].upper()+':/',a)
sys.exit(subprocess.run([ROOT+t[0],*t[1:],*map(f,sys.argv[1:])],stdin=subprocess.DEVNULL if '-' not in sys.argv else None).returncode)
