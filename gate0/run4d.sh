#!/bin/bash
# usage: run4d.sh METHOD [timeout] [extra 4D arguments...]
# Prints 4D's output; returns as soon as a PASS line appears or 4D exits. Stops only the process it started.
here="$(cd "$(dirname "$0")" && pwd)"; m="$1"; t="${2:-40}"; shift 2
app="${FOURD:-/Applications/4D 21.3/4D.app/Contents/MacOS/4D}"; proj="${PROJECT:-$here/probe-test/Project/probe.4DProject}"
# 4D's GUI ignores --startup-method: the project's On Startup method runs the --user-param method instead.
case " $* " in *" --headless "*) start=(--startup-method "$m");; *) start=(--user-param "$m" --opening-mode interpreted);; esac
log="$(mktemp -t run4d)"; "$app" --dataless --project "$proj" "${start[@]}" "$@" >"$log" 2>&1 & p=$!
end=$((SECONDS+t)); ok=1; size=0; quiet=$SECONDS  # a log that stays silent for STALL seconds means a hang or a dialog
while kill -0 $p 2>/dev/null && [ $SECONDS -lt $end ]; do grep -qx PASS "$log" && break; grep -q "Intercepted Dialog" "$log" && { sleep 1; break; }; n=$(stat -f %z "$log"); [ "$n" != "$size" ] && { size=$n; quiet=$SECONDS; }; [ $((SECONDS-quiet)) -ge "${STALL:-10}" ] && break; sleep 0.2; done
grep -qx PASS "$log" && ok=0
for i in $(seq 15); do kill -0 $p 2>/dev/null || break; sleep 0.2; done
if kill -0 $p 2>/dev/null; then [ $ok = 0 ] || echo "STOPPED without PASS"; sample $p 1 -file "${SAMPLE:-/dev/null}" >/dev/null 2>&1; kill $p; for i in $(seq 15); do kill -0 $p 2>/dev/null || break; sleep 0.2; done; kill -9 $p 2>/dev/null; fi
cat "$log"; rm -f "$log"; exit $ok
