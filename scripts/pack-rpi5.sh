#!/usr/bin/env bash
# Optional manual pack (prefer: make M5B=1 BOARD=rpi5 handoff-rpi5)
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
exec make M5B=1 BOARD=rpi5 handoff-rpi5
