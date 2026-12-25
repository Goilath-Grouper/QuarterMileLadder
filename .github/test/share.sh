#!/bin/bash
# Packs a make-believe build with the real Share script, then updates a player's copy with it.
set -e
PW=${PW:-pwsh}; HERE=$(cd "$(dirname "$0")/../.." && pwd); T=$(mktemp -d); cd "$T"; fail=0
ok() { if eval "$2"; then echo "ok   $1"; else echo "FAIL $1"; fail=1; fi; }
mkdir -p proj/Content/QML proj/Content/Python; cp "$HERE/Content/Python/init_unreal.py" proj/Content/Python/; cp -r "$HERE/Updater" "$HERE/NOTES.txt" "$HERE/Credits.txt" "$HERE/QuarterMileLadder.uproject" proj/; echo 1.0.0 > proj/Version.txt
cat > uat <<'F'
#!/bin/bash
for a in "$@"; do case $a in -archivedirectory=*) o=${a#*=};; esac; done; mkdir -p "$o/Windows/QuarterMileLadder/"{Binaries/Win64,Content/Paks,Source} "$o/Windows/Engine/Binaries"
echo exe > "$o/Windows/QuarterMileLadder.exe"; echo ship$RANDOM > "$o/Windows/QuarterMileLadder/Binaries/Win64/QuarterMileLadder-Win64-Shipping.exe"; echo pak > "$o/Windows/QuarterMileLadder/Content/Paks/a.pak"; echo secret > "$o/Windows/QuarterMileLadder/Source/x.cpp"; echo "$@" > "$o/../args"
F
printf '#!/bin/bash\necho "LogCook: Error: no luck"\nexit 25\n' > badtool; chmod +x uat badtool
share() { "$PW" -NoProfile -File proj/Updater/Share.ps1 -NoAsk -Tool "$T/$1" > out.txt 2>&1 && code=0 || code=$?; }
share uat; ok "asks for the materials first" '[ $code = 1 ] && grep -q "materials haven.t" out.txt'
for i in $(grep -oE '^    "M_[A-Za-z0-9]+":' "$HERE/Content/Python/init_unreal.py" | grep -oE "M_[A-Za-z0-9]+"); do echo m > proj/Content/QML/$i.uasset; done
share badtool; ok "failed build is explained" '[ $code = 1 ] && grep -q "no luck" out.txt'
S=proj/Saved/Share; share uat; ok "build packed" '[ $code = 0 ] && [ -s $S/QuarterMileLadder-Windows.zip ]'
unzip -Z1 $S/QuarterMileLadder-Windows.zip > list; ok "game, updater and notes inside" 'grep -qx "Quarter Mile Ladder/QuarterMileLadder.exe" list && grep -qx "Quarter Mile Ladder/QuarterMileLadder/Updater/Update.ps1" list && grep -qx "Quarter Mile Ladder/QuarterMileLadder/Version.txt" list && grep -qx "Quarter Mile Ladder/Read me.txt" list'
ok "no source code inside" '! grep -qE "\.cpp$|Share\.ps1|uproject" list'
unzip -p $S/QuarterMileLadder-Windows.zip "Quarter Mile Ladder/QuarterMileLadder/Updater/repo.txt" | cmp -s - "$HERE/Updater/Share/repo.txt" && r=1 || r=0; ok "players look at the players' page" '[ $r = 1 ]'
mkdir player; (cd player && unzip -q ../$S/QuarterMileLadder-Windows.zip); P="player/Quarter Mile Ladder"; mkdir -p "$P/QuarterMileLadder/Saved"; echo pic > "$P/QuarterMileLadder/Saved/shot.png"; echo friend > "$P/my notes.txt"
echo 1.1.0 > proj/Version.txt; share uat; mkdir -p site/releases/latest/download site/releases/download/v1.1.0; cp $S/latest.json site/releases/latest/download/; cp $S/QuarterMileLadder-Windows.zip site/releases/download/v1.1.0/
python3 -m http.server 8978 --bind 127.0.0.1 -d "$T/site" >/dev/null 2>&1 & W=$!; trap 'kill $W' EXIT; sleep 1
play() { "$PW" -NoProfile -File "$P/QuarterMileLadder/Updater/Update.ps1" -FromGame -NoStart -Repo http://127.0.0.1:8978 > out.txt 2>&1 && code=0 || code=$?; }
cp site/releases/download/v1.1.0/*.zip keep.zip; echo x >> site/releases/download/v1.1.0/QuarterMileLadder-Windows.zip; play; ok "damaged download changes nothing" '[ $code = 1 ] && grep -q 1.0.0 "$P/QuarterMileLadder/Version.txt"'
cp keep.zip site/releases/download/v1.1.0/QuarterMileLadder-Windows.zip; play; ok "player's copy updated" '[ $code = 0 ] && grep -q 1.1.0 "$P/QuarterMileLadder/Version.txt" && cmp -s "$P/QuarterMileLadder/Binaries/Win64/QuarterMileLadder-Win64-Shipping.exe" "$S/Build/Quarter Mile Ladder/QuarterMileLadder/Binaries/Win64/QuarterMileLadder-Win64-Shipping.exe"'
ok "their own files stay, leftovers go" '[ -e "$P/QuarterMileLadder/Saved/shot.png" ] && [ -e "$P/my notes.txt" ] && [ ! -e "$P/_update" ]'
play; ok "nothing to do the second time" '[ $code = 0 ] && grep -q "already have the newest" out.txt'
playgame() { "$PW" -NoProfile -File proj/Updater/Play.ps1 -NoAsk -Tool "$T/$1" -Repo http://127.0.0.1:8978/none > out.txt 2>&1 && code=0 || code=$?; }
rm -f $S/*.zip; playgame uat; ok "play starts what is built" '[ $code = 0 ] && grep -q "Starting version 1.1.0" out.txt && ! grep -q Building out.txt'
echo 1.2.0 > proj/Version.txt; playgame uat; ok "play rebuilds an older one, without packing" '[ $code = 0 ] && grep -q "Starting version 1.2.0" out.txt && [ ! -e $S/QuarterMileLadder-Windows.zip ]'
echo 1.3.0 > proj/Version.txt; playgame badtool; ok "play explains a failed build" '[ $code = 1 ] && grep -q "no luck" out.txt'
[ $fail = 0 ] || cat out.txt; exit $fail
