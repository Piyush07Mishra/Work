#!/bin/sh
set -eu
cd "$(dirname "$0")"
cc -Wall -Wextra file_sender.c -o file_sender
cc -Wall -Wextra file_receiver.c -o file_receiver
echo "Build complete. Run ./file_receiver in Terminal 1 and ./file_sender in Terminal 2."
