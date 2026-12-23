#!/bin/bash
# Saves and loads songs (songs.h) on the simulator's pretend FM-1, and checks its flash ends up exactly as it was
# saved: between two firmwares, on a chip that restarts by itself (as SLOOP's), when it loses power while it's written,
# with a damaged song, and with a song of another FM-1. Again with a board's memory and no PSRAM (--lowmem), and with
# USB commands lost (--faults).
#   SIM=.pio/build/sim-win/program.exe tools/songs-test.sh   on Windows (Git Bash), after pio run -e sim-win
set -e
cd "$(dirname "$0")/.."
if [ -z "$SIM" ]; then
  pio run -s -e sim
  SIM=.pio/build/sim/program
fi
py=$(python3 -c '' 2>/dev/null && echo python3 || echo python)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# sim HOW SCRIPT: runs it on the card in $work/sd
sim() {
  FM1_SD="$work/sd" "$SIM" --headless --fm1 $1 --script "$2; quit" > "$work/log" 2>&1 || true
  if grep -q 'WROTE ITS HEAD' "$work/log"; then
    fail "it wrote the boot area or key_mac"
  fi
}
fail() {
  grep -E 'sim:|job:|recover:|fake fm-1: (its chip|it loses)' "$work/log"
  echo "FAILED: $1" >&2
  exit 1
}
state() { grep 'sim: state' "$work/log" | sed -n "$1p" | tr -d '\r' | cut -d' ' -f3-; }  # the Nth "state"
job() { grep 'sim: job' "$work/log" | sed -n "$1p" | tr -d '\r' | cut -d' ' -f3-; }      # the Nth "done"
same() { [ -n "$2" ] && [ "$2" = "$3" ] || fail "$1: \"$2\", not \"$3\""; }
sha() { sha256sum "$1" 2>/dev/null | cut -c1-64 || shasum -a 256 "$1" | cut -c1-64; }

for how in "" "--lowmem" "--faults"; do
  rm -rf "$work/sd" && mkdir -p "$work/sd"

  sim "$how" "wait 2500; become FM-1_904; save Song_A; done; state; become FM-1_974; save Song_B; done; state; \
load Song_A; done; state; load Song_B; done; state"
  for i in 1 2 3 4; do same "job $i" "$(job $i)" ok; done
  a=$(state 1) b=$(state 2)
  [ "$a" != "$b" ] || fail "the two firmwares are the same"
  same "Song A loaded over B" "$(state 3)" "$a"
  same "Song B loaded over A" "$(state 4)" "$b"
  same "the backup made before loading A" "$(sha "$work/sd/backups/fm1-1-FM-1_974.bin")" "${b#* }"
  same "the backup made before loading B" "$(sha "$work/sd/backups/fm1-2-FM-1_904.bin")" "${a#* }"

  sim "$how" "wait 2500; become FM-1_974; restarts 4000; load Song_A; done; state; power Song_A; done; state"
  case "$(job 1)" in failed:*"Nothing on the FM-1 changed."*) ;; *) fail "its chip restarted, and it said: $(job 1)" ;; esac
  same "its chip restarted by itself: unchanged" "$(state 1)" "$b"
  same "then at power-on" "$(state 2)" "$a"

  sim "$how" "wait 2500; become FM-1_974; dies 20; load Song_A; done; state; power Song_A; done; state"
  case "$(job 1)" in failed:*"stopped partway"*) ;; *) fail "it lost power, and it said: $(job 1)" ;; esac
  case "$(state 1)" in none*) ;; *) fail "it lost power, and still started" ;; esac
  same "then at power-on" "$(state 2)" "$a"

  # a byte changed; and a song of another FM-1: its own boot area and key_mac, which must not go on this one
  "$py" -I - "$work/sd/songs" <<'PY'
import hashlib, re, sys
d = sys.argv[1]
b = bytearray(open(d + '/Song A.bin', 'rb').read())
t = open(d + '/Song A.txt').read()
b[0x100] ^= 0xFF
b[0xFF010] ^= 0xFF
open(d + '/Other.bin', 'wb').write(b)
open(d + '/Other.txt', 'w').write(re.sub('sha256   .*', 'sha256   ' + hashlib.sha256(b).hexdigest(), t))
b[0x50000] ^= 1
open(d + '/Damaged.bin', 'wb').write(b)
open(d + '/Damaged.txt', 'w').write(open(d + '/Other.txt').read())
PY
  sim "$how" "wait 2500; become FM-1_974; load Damaged; done; state; load Other; done; state"
  case "$(job 1)" in failed:*damaged*) ;; *) fail "a damaged song, and it said: $(job 1)" ;; esac
  same "a damaged song: unchanged" "$(state 1)" "$b"
  same "another FM-1's song" "$(state 2)" "$a"
  if ls -R "$work/sd" | grep -qE '\.(tmp|part)$'; then
    fail "a .tmp or .part was left on the card"
  fi
  echo "songs ${how:-(as it is)}: ok"
done
echo ok
