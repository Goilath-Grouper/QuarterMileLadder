#!/bin/bash
# Runs the real updater against a make-believe project and release page.
set -e
PW=${PW:-pwsh}; HERE=$(cd "$(dirname "$0")/../.." && pwd); T=$(mktemp -d); cd "$T"; fail=0
ok() { if eval "$2"; then echo "ok   $1"; else echo "FAIL $1"; fail=1; fi; }
project() { rm -rf p; mkdir -p "p/My Game"/{Source/Old,Binaries,Content/QML,Config,Updater,Saved/SaveGames,Plugins/DLSS,Plugins/Other}; cd "p/My Game"; echo '{"EngineAssociation":"5.8"}' > QuarterMileLadder.uproject; echo gone > Source/Old/dropped.cpp; echo old > Source/a.cpp; echo old > Binaries/game.dll; echo made > Content/QML/made.uasset; echo old > Config/c.ini; echo career > Saved/SaveGames/career.sav; echo dl > Plugins/DLSS/x; echo mine > Plugins/Other/y; cp "$HERE/Updater/Update.ps1" Updater/; [ -n "$1" ] && echo "$1" > Version.txt; cd "$T"; }
release() { rm -rf site b; mkdir -p site/releases/latest/download "site/releases/download/v$1" b/QuarterMileLadder/{Source,Content,Config,Updater}; cd b/QuarterMileLadder; echo '{"EngineAssociation":"5.8"}' > QuarterMileLadder.uproject; echo "$1" > Version.txt; echo new > Source/a.cpp; echo new > Content/n.bin; echo new > Config/c.ini; cp "$HERE/Updater/Update.ps1" Updater/; cd ..; python3 -m zipfile -c "../site/releases/download/v$1/g.zip" QuarterMileLadder; cd ..; h=$(sha256sum "site/releases/download/v$1/g.zip" | cut -d' ' -f1); [ -n "$2" ] && h=$(printf '0%.0s' {1..64}); echo "{\"version\":\"$1\",\"file\":\"g.zip\",\"sha256\":\"$h\",\"notes\":\"Things\"}" > site/releases/latest/download/latest.json; }
run() { "$PW" -NoProfile -File "$T/p/My Game/Updater/Update.ps1" -NoStart -Repo http://127.0.0.1:8977 -BuildTool "$1" > out.txt 2>&1 && code=0 || code=$?; }
printf '#!/bin/bash\necho "$@" > %s/args\nexit 0\n' "$T" > good; printf '#!/bin/bash\necho "a.cpp(3): error C2065: no"\nexit 6\n' > broken; chmod +x good broken
mkdir site; python3 -m http.server 8977 --bind 127.0.0.1 -d "$T" >/dev/null 2>&1 & S=$!; trap 'kill $S' EXIT; sleep 1
# the server shows the whole folder, so give the page its own address
run() { "$PW" -NoProfile -File "$T/p/My Game/Updater/Update.ps1" -NoStart -Repo http://127.0.0.1:8977/site -BuildTool "$1" > out.txt 2>&1 && code=0 || code=$?; }
G="p/My Game"
project 1.2.0; release 1.10.0; run "$T/good"
ok "1.10.0 beats 1.2.0" '[ $code = 0 ] && grep -q 1.10.0 "$G/Version.txt"'; ok "new source in, dropped files gone" 'grep -q new "$G/Source/a.cpp" && [ ! -e "$G/Source/Old" ]'; ok "files Unreal made stay" '[ -e "$G/Content/QML/made.uasset" ] && [ -e "$G/Content/n.bin" ]'; ok "career untouched" 'grep -q career "$G/Saved/SaveGames/career.sav"'; ok "NVIDIA plugin moved, others left" '[ -e "$G/Saved/Plugins/DLSS/x" ] && [ ! -e "$G/Plugins/DLSS" ] && [ -e "$G/Plugins/Other/y" ]'; ok "old build cleared" '[ ! -e "$G/Binaries/game.dll" ]'; ok "build got the project" 'grep -q "My Game/QuarterMileLadder.uproject" args'
run "$T/good"; ok "nothing to do the second time" '[ $code = 0 ] && grep -q "already have the newest" out.txt'
project 1.2.0; run "$T/broken"
ok "failed build is reported" '[ $code = 1 ] && grep -q C2065 out.txt && grep -q "old version is back" out.txt'; ok "failed build is undone" 'grep -q old "$G/Source/a.cpp" && [ -e "$G/Source/Old/dropped.cpp" ] && grep -q old "$G/Config/c.ini" && grep -q old "$G/Binaries/game.dll" && grep -q 1.2.0 "$G/Version.txt" && [ -e "$G/Content/QML/made.uasset" ]'
project ""; run "$T/broken"; ok "undone without a version file too" '[ ! -e "$G/Version.txt" ]'
project 1.2.0; release 1.10.0 bad; run "$T/good"; ok "damaged download changes nothing" '[ $code = 1 ] && grep -q damaged out.txt && grep -q old "$G/Source/a.cpp" && [ -e "$G/Plugins/DLSS/x" ]'
rm -rf site; run "$T/good"; ok "no release page changes nothing" '[ $code = 1 ] && grep -q "reach the update page" out.txt && grep -q old "$G/Source/a.cpp"'
[ $fail = 0 ] || cat out.txt; exit $fail
