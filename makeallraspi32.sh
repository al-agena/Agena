#!/usr/bin/sh

# you may have to change file permissions before compilation:
# chmod -R 755 .
# chown -R <username> .

# Always run with sudo:
# sudo sh makeallraspi.sh

cd src
sh makeraspi.sh
cd ..
cd ../../fltk-1.4.4/editor
make clean
make
cd ../..
