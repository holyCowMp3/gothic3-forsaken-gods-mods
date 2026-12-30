#!/bin/zsh
# build.sh OUT.dll : builds PhysXLoader.dll (macOS; needs Xcode's clang and "brew install emscripten" for lld and llvm-dlltool).
# xgen.h (SSE2 copies of the game's own x87 functions) is not in the repository: it is made here from YOUR game files.
#   GAME="/path/to/Gothic 3 Forsaken Gods" ./build.sh PhysXLoader.dll
set -e; OUT="${1:A}"; cd "${0:A:h}"; L=${LLVM:-$(ls -d /opt/homebrew/Cellar/emscripten/*/libexec/llvm/bin | head -1)}; T=$(mktemp -d); trap 'rm -rf $T' EXIT
if [ ! -f xgen.h ]; then : "${GAME:?set GAME to the game folder}"; X="$T/x"; mkdir "$X"; cp translate/*.py "$X"; ( cd "$X"
  for m in SharedBase Engine PhysXCore Game fmodex; do xcrun objdump -d --x86-asm-syntax=intel "$GAME/$m.dll" > $m.raw & done; wait
  mkdir gen; GAME="$GAME" NOCOV=1 python3 gen.py gen "$OLDPWD"/translate/hot/{fly1,ld3,fm2,ld2,fmod}.hot | grep '^functions' ); mv "$X/gen/xgen.h" .; fi
CF=(-target i686-pc-windows-gnu -O2 -msse2 -mfpmath=sse -fno-math-errno -ffreestanding -fno-builtin -mno-stack-arg-probe -fno-stack-protector -w)
"$L/llvm-dlltool" -k -m i386 -d kf.def -l $T/kf.lib; "$L/llvm-dlltool" -k -m i386 -d u32.def -l $T/u32.lib
ln -s "$L/lld" $T/lld-link; clang $CF -c fast.c -o $T/fd.obj
EX=(); for f in _NxCreatePhysicsSDK@16 _NxGetFoundationSDK@0 _NxGetPhysicsSDK@0 _NxGetPhysicsSDKAllocator@0 _NxGetUtilLib@0 _NxReleasePhysicsSDK@4; do EX+="/export:$f=PhysXLoader_orig.$f"; done
$T/lld-link /dll /entry:DllMain@12 /nodefaultlib /safeseh:no /machine:x86 /base:0x6a000000 /Brepro $EX $T/fd.obj $T/kf.lib $T/u32.lib "/out:$OUT"
rm -f "${OUT:r}.lib"; echo "built $OUT"
