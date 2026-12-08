#!/bin/bash
set -e
cd /mnt/d/Roff.io/biggRoff.ioV2/Server/build
make -j4 rrolf-server
echo "SERVER_BUILD_OK"
