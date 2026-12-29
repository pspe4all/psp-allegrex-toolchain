# Configure and build the LLVM of the PSP on Windows. LLVM's sources and its build stay out of this repository.
#
#   llvm-allegrex\build.ps1 [-Root FOLDER] [-Jobs 6] [-Targets clang,lld] [-Configure]
#
# Root, or the variable PSP_LLVM, holds src (our LLVM, brought by fetch.py) and build. Few jobs by default: a file of LLVM
# takes up to 1 GB of memory to compile, and a link more, so there is only one link at a time.
param(
    [string]   $Root = $env:PSP_LLVM,
    [int]      $Jobs = 6,
    [string[]] $Targets = @('clang', 'lld', 'llc', 'llvm-mc', 'llvm-objdump', 'llvm-readobj', 'llvm-ar', 'llvm-nm', 'llvm-objcopy'),
    [switch]   $Configure
)
$ErrorActionPreference = 'Stop'
if (-not $Root) { throw 'Give -Root, or set PSP_LLVM' }
$Targets = $Targets -split ',' # pwsh -File gives a list as one string

if (-not $env:VSCMD_VER) {
    $vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (-not $vs) { throw 'No Visual Studio with the C++ tools' }
    cmd /c "`"$vs\VC\Auxiliary\Build\vcvars64.bat`" >nul && set" | ForEach-Object {
        if ($_ -match '^([^=]+)=(.*)$') { Set-Item "env:$($matches[1])" $matches[2] }
    }
}

# ninja finds the files that cl includes in its messages, in the encoding that CMake saw. In another one, a change
# of a header or of a .td compiles nothing: "ninja -t deps" then shows "#deps 0".
chcp ([cultureinfo]::CurrentCulture.TextInfo.OEMCodePage) | Out-Null

$build = "$Root\build"
if ($Configure -or -not (Test-Path "$build\build.ninja")) {
    cmake -G Ninja -S "$Root\src\llvm" -B $build `
        -DCMAKE_BUILD_TYPE=Release `
        -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl `
        -DLLVM_ENABLE_PROJECTS='clang;lld' `
        -DLLVM_TARGETS_TO_BUILD=Mips `
        -DLLVM_DEFAULT_TARGET_TRIPLE=mipsallegrexel-sony-psp `
        -DLLVM_ENABLE_ASSERTIONS=ON `
        -DLLVM_PARALLEL_LINK_JOBS=1 `
        -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF -DLLVM_ENABLE_LIBXML2=OFF `
        -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_DOCS=OFF `
        -DCLANG_ENABLE_STATIC_ANALYZER=OFF -DCLANG_ENABLE_ARCMT=OFF
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
ninja -C $build -j $Jobs @Targets
exit $LASTEXITCODE
