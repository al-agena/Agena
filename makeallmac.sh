cd src
sh makemacosx.sh
sudo cp libagena.a /usr/local/lib
cd ..
cd ports
cd xml
make -f makefile.macosx clean
make -f makefile.macosx
make -f makefile.macosx install
cd ..
cd g2agena
make clean
chmod a+x ./configure
#./configure
./configure --x-libraries=/usr/X11/lib --x-includes=/usr/X11/include --disable-dependency-tracking
make
cd gdi
make -f makefile.macosx clean
make -f makefile.macosx
make -f makefile.macosx install
cd ../../..
cd ../fltk-1.4.4/editor
make clean
make
cd ../../agena
