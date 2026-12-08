#!/usr/bin/sh

# you may have to change file permissions before compilation:
# chmod -R 755 .
# chown -R <username> .
cd src
sh makestretch.sh
sudo cp libagena.* /usr/local/lib
cd ../../fltk-1.4.5/editor
make -f Makefile.debian32 clean
make -f Makefile.debian32
cd ../..
