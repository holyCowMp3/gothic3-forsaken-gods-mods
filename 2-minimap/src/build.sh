#!/bin/zsh
# build.sh OUT.dll [flags] : needs Xcode clang and "brew install emscripten" (lld, llvm-dlltool)
cd "$(dirname "$0")"; L=$(ls -d /opt/homebrew/Cellar/emscripten/*/libexec/llvm/bin | head -1); O=$1; shift; T=$(mktemp -d)
clang -target i686-pc-windows-gnu -O2 -msse2 -mfpmath=sse -fno-math-errno -ffreestanding -fno-builtin -mno-stack-arg-probe -fno-stack-protector -fshort-wchar -w "$@" -c minimap.c -o $T/m.obj || exit 1
for d in kernel32 user32 gdi32; do "$L/llvm-dlltool" -k -m i386 -d $d.def -l $T/$d.lib || exit 1; done
ln -s "$L/lld" $T/lld-link; $T/lld-link /dll /entry:DllMain@12 /nodefaultlib /safeseh:no /machine:x86 /base:0x69000000 "/export:_ScriptInit@0=ScriptInitImpl" $T/m.obj $T/kernel32.lib $T/user32.lib $T/gdi32.lib "/out:$O"; rm -rf $T
