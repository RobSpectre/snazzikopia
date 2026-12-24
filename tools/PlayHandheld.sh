#!/bin/sh
# Place beside the packaged Linux game. Keep the HUD at 720p and scale the 3D scene.
set -eu
cd "$(dirname "$0")"
exec sh ./Snazzikopia.sh -SnazHandheld -sm5 -windowed -ResX=1280 -ResY=720 -nosplash "$@"
