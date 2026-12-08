#!/bin/bash
set -e
export PATH="/mnt/d/Roff.io/biggRoff.ioV2/emsdk/upstream/bin:/mnt/d/Roff.io/biggRoff.ioV2/emsdk/upstream/emscripten:$PATH"
export EMSDK="/mnt/d/Roff.io/biggRoff.ioV2/emsdk"
export EM_CONFIG="/mnt/d/Roff.io/biggRoff.ioV2/emsdk/.emscripten"

cd /mnt/d/Roff.io/biggRoff.ioV2/Client/build
make -j4 rrolf-client

cp -f /mnt/d/Roff.io/biggRoff.ioV2/Client/build/rrolf-client.js /mnt/d/Roff.io/biggRoff.ioV2/Client/build/rrolf-client.wasm /mnt/d/Roff.io/biggRoff.ioV2/Client/public/
cp -f /mnt/d/Roff.io/biggRoff.ioV2/Client/build/rrolf-client.js /mnt/d/Roff.io/biggRoff.ioV2/Client/build/rrolf-client.wasm /mnt/d/Roff.io/biggRoff.ioV2/public/
echo "CLIENT_BUILD_OK"
