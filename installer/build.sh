#!/bin/zsh
# build.sh OUT.exe : builds the Windows installer (macOS; Xcode clang and "brew install emscripten" for lld, llvm-dlltool, llvm-rc)
set -e; OUT="${1:A}"; cd "${0:A:h}"; L=${LLVM:-$(ls -d /opt/homebrew/Cellar/emscripten/*/libexec/llvm/bin | head -1)}; T=$(mktemp -d); trap 'rm -rf $T' EXIT
lib(){ local d=$1; shift; print -l "LIBRARY $d.dll" EXPORTS "$@" > $T/$d.def; "$L/llvm-dlltool" -k -m i386 -d $T/$d.def -l $T/$d.lib; }
lib kernel32 GetModuleHandleW@4 GetModuleFileNameW@12 GetCommandLineW@0 ExitProcess@4 GetLastError@0 GetUserDefaultUILanguage@0 CreateFileW@28 ReadFile@20 WriteFile@20 CloseHandle@4 SetFilePointer@16 CopyFileW@12 MoveFileExW@12 DeleteFileW@4 GetFileAttributesW@4 SetFileAttributesW@8 CreateDirectoryW@8 WideCharToMultiByte@32
lib user32 MessageBoxW@16 wsprintfW RegisterClassW@4 CreateWindowExW@48 GetMessageW@16 TranslateMessage@4 DispatchMessageW@4 IsDialogMessageW@8 DefWindowProcW@16 PostQuitMessage@4 SendMessageW@16 SetWindowTextW@8 GetWindowTextW@12 LoadCursorW@8 UpdateWindow@4 ShowWindow@8 GetSystemMetrics@4
lib advapi32 RegOpenKeyExW@20 RegQueryValueExW@24 RegCloseKey@4
lib shell32 SHBrowseForFolderW@4 SHGetPathFromIDListW@8 CommandLineToArgvW@8
lib ole32 CoTaskMemFree@4 CoInitialize@4
lib gdi32 GetStockObject@4
"$L/llvm-rc" /no-preprocess /fo $T/app.res app.rc >/dev/null; ln -s "$L/lld" $T/lld-link
clang -target i686-pc-windows-gnu -O2 -ffreestanding -fno-builtin -mno-stack-arg-probe -fno-stack-protector -fshort-wchar -Wno-everything -DENGINE_STAMP=0x4ede018au -DGAME_STAMP=0x4ede02e4u -c gothic3mods.c -o $T/i.obj
$T/lld-link /subsystem:windows,5.01 /entry:start /nodefaultlib /safeseh:no /machine:x86 /Brepro /stack:1048576,262144 $T/i.obj $T/app.res $T/*.lib "/out:$OUT"; echo "built $OUT"
