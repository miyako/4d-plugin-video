#!/bin/bash
# usage: shoot.sh WORK_FOLDER   (see README.md; FOURD names another 4D executable)
# Makes the clips and the demo project in WORK_FOLDER, runs 4D once for each language, both at the same time,
# and leaves the captures in WORK_FOLDER/shots. The clips are played from a small disk image named "Clips",
# so that the path shown in the player is short and says nothing about this computer.
set -e
here="$(cd "$(dirname "$0")" && pwd)"; repo="$here/../.."; work="$1"; mkdir -p "$work"
[ -d "$work/clips" ] || { xcrun swiftc -O "$here/make_clips.swift" -o "$work/make_clips"; "$work/make_clips" "$work/clips"; }
[ -f "$work/clips.dmg" ] || hdiutil create -quiet -volname Clips -srcfolder "$work/clips" "$work/clips.dmg"
[ -e /Volumes/Clips ] && { echo "/Volumes/Clips is in use"; exit 1; }
hdiutil attach -quiet -nobrowse -readonly "$work/clips.dmg"; trap 'hdiutil detach -quiet /Volumes/Clips' EXIT
export FOURD="${FOURD:-/Applications/4D 21 R5 (100235)/4D.app/Contents/MacOS/4D}" STALL=20
run() { PROJECT="$(python3 "$here/make_project.py" "$work/project-$1" /Volumes/Clips "$work/shots")" bash "$repo/gate0/run4d.sh" "shots_$1" 90 | sed "s/^/$1: /"; return "${PIPESTATUS[0]}"; }
run en & a=$!; run ja & b=$!; code=0; wait $a || code=1; wait $b || code=1; exit $code
