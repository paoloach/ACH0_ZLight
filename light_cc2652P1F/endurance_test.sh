#!/usr/bin/env bash
# Endurance / characterization test for light.achdjian_electronics_zlightp1f
# Cycle ON -> 5s -> OFF -> 5s, for up to 5h.
# State is read at the END of each 5s hold (fully settled, past the 2s transition),
# so timing is not a confound. Command mismatches are LOGGED but do NOT stop the test;
# the goal is to characterize intermittent wedges and run to completion. A true hard
# freeze is detected out-of-band via the serial heartbeat ([WDT] feeds).
set -u

HA="http://192.168.1.170:8123"
TOKEN="eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJmOTlkZmNlY2M2YTU0NGMzYjU4ZTBiYjg1Y2Q5MGViYiIsImlhdCI6MTc4MDIyODE4NiwiZXhwIjoyMDk1NTg4MTg2fQ.jPyuICn_F0RoWN39WD5YYFd8ubMlqRV4WirQeHlSAxQ"
ENTITY="light.achdjian_electronics_zlightp1f"

DIR="$(cd "$(dirname "$0")" && pwd)"
LOG="$DIR/endurance_test.log"
STATUS="$DIR/endurance_status.txt"

MAX_SECONDS=$((5 * 3600))
HOLD=5                 # seconds in each state before reading (>2s transition)

start=$(date +%s)
cycle=0
fail_on=0; fail_off=0   # cumulative mismatch counters
streak=0; max_streak=0  # consecutive-mismatch streak (any command)

log() { printf '%s %s\n' "$(date '+%Y-%m-%d %H:%M:%S')" "$*" >> "$LOG"; }

get_state() {
  curl -s -m 8 -H "Authorization: Bearer $TOKEN" \
    "$HA/api/states/$ENTITY" 2>/dev/null \
    | grep -oE '"state":"[^"]*"' | head -1 | cut -d'"' -f4
}

# $1 = on|off ; fires service then (after HOLD) reads state. Echoes the read state.
fire() {
  local want="$1" svc
  [ "$want" = "on" ] && svc="turn_on" || svc="turn_off"
  curl -s -m 10 -X POST -H "Authorization: Bearer $TOKEN" \
    -H "Content-Type: application/json" \
    -d "{\"entity_id\":\"$ENTITY\"}" \
    "$HA/api/services/light/$svc" >/dev/null 2>&1
  sleep "$HOLD"
  get_state
}

echo "started pid=$$ $(date)" > "$STATUS"
log "=== ENDURANCE TEST START pid=$$ entity=$ENTITY max=${MAX_SECONDS}s hold=${HOLD}s (no auto-stop on mismatch) ==="

while :; do
  now=$(date +%s); elapsed=$((now - start))
  if [ "$elapsed" -ge "$MAX_SECONDS" ]; then
    log "=== DONE: reached ${MAX_SECONDS}s. cycles=$cycle fail_on=$fail_on fail_off=$fail_off max_streak=$max_streak ==="
    echo "FINISHED ok cycles=$cycle fail_on=$fail_on fail_off=$fail_off max_streak=$max_streak $(date)" > "$STATUS"
    break
  fi

  cycle=$((cycle + 1))

  s_on="$(fire on)"
  if [ "$s_on" = "on" ]; then ok_on=1; else ok_on=0; fail_on=$((fail_on+1)); log "ANOMALY cycle=$cycle ON  -> state='$s_on' (expected on)  elapsed=${elapsed}s"; fi

  s_off="$(fire off)"
  if [ "$s_off" = "off" ]; then ok_off=1; else ok_off=0; fail_off=$((fail_off+1)); log "ANOMALY cycle=$cycle OFF -> state='$s_off' (expected off) elapsed=${elapsed}s"; fi

  if [ "$ok_on" -eq 1 ] && [ "$ok_off" -eq 1 ]; then
    streak=0
  else
    streak=$((streak+1)); [ "$streak" -gt "$max_streak" ] && max_streak=$streak
    [ "$streak" -ge 5 ] && log "NOTE sustained mismatch streak=$streak at cycle=$cycle elapsed=${elapsed}s"
  fi

  [ $((cycle % 60)) -eq 0 ] && log "progress: cycle=$cycle elapsed=${elapsed}s fail_on=$fail_on fail_off=$fail_off max_streak=$max_streak"
  echo "RUNNING cycle=$cycle elapsed=${elapsed}s last=on:$ok_on/off:$ok_off streak=$streak fail_on=$fail_on fail_off=$fail_off max_streak=$max_streak $(date)" > "$STATUS"
done

log "=== TEST ENDED ==="
