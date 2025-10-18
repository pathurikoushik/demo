#!/usr/bin/env bash
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
export PYTHONPATH="$ROOT:$PYTHONPATH"
exec python3 -m uvicorn api.server:app --host 0.0.0.0 --port 8000 --reload
