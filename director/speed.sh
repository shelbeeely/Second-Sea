#!/bin/bash
# How fast does a machine draw? In Jack's film: the cabin, which keeps every core busy, the ride, and the tail at rest,
# which one core draws alone. The first two come again at the end, because a phone gets hot and slows down.
#   director/speed.sh pack FOLDER    puts together what these frames need, about 80 MB
#   director/speed.sh DIRECTOR       draws them, from inside that folder
# It prints seconds, with the start-up in them (the first line is little else), and the checksum of the picture,
# which has to be the same on every machine.
set -eo pipefail
if [ "$1" = pack ]; then
  mkdir -p "$2"
  # If a frame comes to need another file, GitHub's own run in the folder stops, before the phone gets it.
  exec cp --parents shots/arrival.json build/cache/{solver.id,{sky,sea1360,rain270,sea1560,rain030}.bin} director/speed.sh \
    local-assets/{coast.tri,center.rgb,into_the_cit.obj,jack.bin,jack.jtx,neon.bin,rooms.bin} "$2"
fi
TIMEFORMAT=%R
draw() {                                        # name, frame of the film, width
  { time sum=$("$director" shots/arrival.json raw $(($2-1596)) $(($2-1595)) "$3" | sha256sum | cut -c1-12); } 2> seconds.txt ||
    { cat seconds.txt >&2; exit 1; }
  echo "$1 $(tail -1 seconds.txt) $sum"
}
director=$1
draw start 640 160
draw cabin 640 640
draw ride 3000 640
draw tail 4200 640
draw cabin-again 640 640
draw ride-again 3000 640
