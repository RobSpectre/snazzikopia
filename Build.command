#!/usr/bin/env bash
# macOS (double-click) and Linux. The default action opens the game.
set -eu
cd "$(dirname "$0")"
case "$(uname -s)" in
  Darwin) host=Mac; default_engine="/Users/Shared/Epic Games/UE_5.5" ;;
  Linux)  host=Linux; default_engine="$HOME/UnrealEngine" ;;
  *) echo 'Use Build.bat on Windows.' >&2; exit 1 ;;
esac
export UE_ROOT="${UE_ROOT:-$default_engine}"
bundled="$UE_ROOT/Engine/Binaries/ThirdParty/Python3/$host/bin/python3"
if [ -x "$bundled" ]; then
  exec "$bundled" tools/native.py "$@"
fi
exec python3 tools/native.py "$@"
