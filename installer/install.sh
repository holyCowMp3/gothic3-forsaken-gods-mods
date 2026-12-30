#!/bin/bash
# Mac + CrossOver: ./install.sh [install|remove] [perf] [map] [voice]     (without names: every mod that is in files/)
# The game is looked for in all CrossOver bottles; to name it yourself: GAME="/path/to/Gothic 3 Forsaken Gods" ./install.sh
set -u; SRC="$(cd "$(dirname "$0")" && pwd)/files"; MODE=install; WHAT=()
for a in "$@"; do case "$a" in install|remove) MODE=$a;; perf|map|voice) WHAT+=("$a");; *) echo "Не розумію: $a / unknown: $a"; exit 2;; esac; done
die(){ echo "✗ $*"; exit 1; }
if [ -z "${GAME:-}" ]; then n=0; while IFS= read -r g; do GAME="${g%/*}"; n=$((n+1)); echo "  $GAME"; done < <(find "$HOME/Library/Application Support/CrossOver/Bottles" -maxdepth 9 -name 'Gothic III Forsaken Gods.exe' 2>/dev/null)
  [ $n = 1 ] || die "Знайдено ігор: $n. Вкажи папку: GAME=\"/шлях/до/Gothic 3 Forsaken Gods\" ./install.sh"; fi
[ -f "$GAME/Engine.dll" ] && [ -f "$GAME/Gothic III Forsaken Gods.exe" ] || die "Тут немає Gothic 3 Forsaken Gods: $GAME"
pgrep -f '^[A-Z]:.*Gothic III Forsaken Gods.exe' >/dev/null && die "Гра запущена, закрий її. / Close the game first."
stamp(){ local o; o=$(od -An -tu4 -j60 -N4 "$1" | tr -d ' '); od -An -tx4 -j$((o+8)) -N4 "$1" | tr -d ' '; }
if [ $MODE = install ]; then [ "$(stamp "$GAME/Engine.dll")" = 4ede018a ] && [ "$(stamp "$GAME/Game.dll")" = 4ede02e4 ] || die "Інша версія гри. Потрібна Forsaken Gods Enhanced Edition 2.01 зі Steam."; fi
[ ${#WHAT[@]} -gt 0 ] || { if [ $MODE = install ]; then [ -d "$SRC/performance" ] && WHAT+=(perf); [ -d "$SRC/minimap" ] && WHAT+=(map); [ -f "$SRC/voice/Speech_English.mod" ] && WHAT+=(voice); else WHAT=(perf map); fi; }
put(){ cp "$1" "$2.new" && mv -f "$2.new" "$2" || die "Не вдалося записати $2"; }
ours(){ grep -aq 'PhysXLoader_orig\.' "$1"; }
P="$GAME/PhysXLoader.dll"; O="$GAME/PhysXLoader_orig.dll"; D="$GAME/scripts"; V="$GAME/Data/Speech_English.mod"
for w in "${WHAT[@]}"; do case $MODE-$w in
install-perf) [ -f "$SRC/performance/PhysXLoader.dll" ] || die "Немає файлів моду"
  if ours "$P"; then [ -f "$O" ] || die "Немає PhysXLoader_orig.dll: перевір файли гри у Steam і повтори."; else [ -f "$P" ] || die "Немає PhysXLoader.dll: перевір файли гри у Steam."; mv -f "$P" "$O" || die "Немає доступу до $P"; fi
  cp "$SRC/performance/PhysXLoader.dll" "$P.new" && mv -f "$P.new" "$P" || { [ -f "$P" ] || mv -f "$O" "$P"; die "Не вдалося записати $P"; }; echo "✓ Швидкодія: встановлено";;
remove-perf) if ours "$P"; then [ -f "$O" ] || die "Немає PhysXLoader_orig.dll: перевір файли гри у Steam."; mv -f "$O" "$P"; elif [ -f "$P" ]; then rm -f "$O"; fi; rm -f "$GAME/FastMath.log"; echo "✓ Швидкодія: видалено";;
install-map) mkdir -p "$D"; put "$SRC/minimap/Minimap.map" "$D/Minimap.map"; [ -f "$D/Minimap.ini" ] || put "$SRC/minimap/Minimap.ini" "$D/Minimap.ini"; put "$SRC/minimap/Script_Minimap.dll" "$D/Script_Minimap.dll"; echo "✓ Мінікарта: встановлено";;
remove-map) rm -f "$D/Script_Minimap.dll" "$D/Minimap.map" "$D/Minimap.ini" "$D/Minimap.log"; echo "✓ Мінікарта: видалено";;
install-voice) [ -f "$SRC/voice/Speech_English.mod" ] || die "Поклади озвучку в files/voice/Speech_English.mod"; [ -f "$V" ] && [ ! -f "$V.off" ] && mv "$V" "$V.off"; put "$SRC/voice/Speech_English.mod" "$V"; echo "✓ Озвучка: встановлено (мова озвучки в грі: English)";;
remove-voice) [ -f "$V" ] && mv -f "$V" "$V.off"; echo "✓ Озвучка: вимкнено (файл лишився як Speech_English.mod.off)";;
esac; done
