#!/bin/bash
GUI=/home/chill/discord_online/build/discord_online
while true; do
  if pgrep -x Discord >/dev/null; then
    if ! pgrep -f "$GUI" >/dev/null 2>&1; then
      "$GUI" 2>/dev/null &
    fi
  else
    pkill -f "$GUI" 2>/dev/null
  fi
  sleep 3
done
