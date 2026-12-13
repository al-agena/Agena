#!/usr/bin/sh

# you may have to change file permissions before compilation:
# chmod -R 755 .
# chown -R <username> .
# This script is to be run in the `root` agena folder.
cd src
sh makedebian.sh
sudo cp libagena.* /usr/local/lib

cd ../../fltk-1.4.5/editor
make -f makefile.debian64 clean
make -f makefile.debian64
cd ../..
