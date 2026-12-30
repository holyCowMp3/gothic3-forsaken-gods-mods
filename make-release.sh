#!/bin/zsh
# make-release.sh VERSION PERF_DIR MINIMAP_DIR : packs dist/*.zip from built files (PERF_DIR has PhysXLoader.dll, MINIMAP_DIR has Script_Minimap.dll, Minimap.map, Minimap.ini)
set -e; V=$1; P="${2:A}"; M="${3:A}"; cd "${0:A:h}"; rm -rf dist; A=dist/Gothic3-FG-Mods-$V; mkdir -p $A/files/{performance,minimap} dist/performance-$V dist/minimap-$V
cp "$P/PhysXLoader.dll" $A/files/performance/; cp "$M"/{Script_Minimap.dll,Minimap.map,Minimap.ini} $A/files/minimap/; ./installer/build.sh $A/Gothic3Mods.exe; cp installer/install.sh README.md README.en.md $A/
cp $A/files/performance/* 1-performance/README.md dist/performance-$V/; cp $A/files/minimap/* 2-minimap/README.md dist/minimap-$V/
cd dist; for d in *-$V; do zip -qr -9 -X $d.zip $d & done; wait; shasum -a 256 *.zip | tee SHA256SUMS.txt
