#!/bin/sh
cd src
sh makeopensuse.sh
cd ..

cd ../../../../fltk-1.4.5/editor
make -f makefile.fedora clean
make -f makefile.fedora
cd ../../agena
