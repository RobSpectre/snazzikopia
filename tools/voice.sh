#!/usr/bin/env bash
# Cut only Rob's spoken recollections from his own Snazzimon Go files.
set -eu
cd "$(dirname "$0")/.."
mkdir -p Content/Voice
excerpt() {
  ffmpeg -hide_banner -loglevel error -y -ss "$2" -i "$1" -t "$3" -vn -af "afade=t=in:d=0.05,areverse,afade=t=in:d=0.16,areverse" -ac 1 -ar 24000 -c:a pcm_s16le "Content/Voice/$4.wav"
}
excerpt "$1/01.mp4" 0 14.5 bowery
excerpt "$1/02.mp4" 23.3 14.3 magic
excerpt "$1/03.mp4" 12.2 16.5 jim
excerpt "$1/04.mp4" 95.1 11.3 shed
excerpt "$1/05.mp4" 47.2 21.8 picnic
excerpt "$1/06.mp4" 53.1 11.0 firehouse
