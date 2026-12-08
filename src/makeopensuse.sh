#!/bin/sh
# This script builds Agena and the plus packages on Linux
# Execute this script in the Agena src folder

# Interrupts script on any error during compilation
set -e

make clean
make config
make opensuse -j$(nproc)
sh makeplusopensuse.sh
make install

