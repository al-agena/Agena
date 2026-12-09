#!/bin/sh
# compile and install skript for the plus package for Intel Debian
# execute this batch file in the .../agena/src folder by typing:
# sh makeplusstretch.sh

# Configure gmp and mpfr on 32-bit Linux as follows to prevent Valgrind from crashing:
# GMP:
# export CFLAGS="-O2 -march=i686 -mno-avx -mno-fma"
# ./configure ABI=32 CFLAGS="-O2 -march=i686 -mno-avx -mno-fma" --prefix=/usr/local --disable-assembly
# MPFR:
# ./configure --prefix=/usr/local --disable-assembly

export OPTIONS="-DLUA_USE_LINUX -DDEBIAN -Wall -O2 -g -shared -fgnu89-inline -fPIC -I../src -L../src"
export MYFLAGS="-fgnu89-inline -fPIC"
export EXPORTTO="../lib"

# delete *.o files not deleted by make clean
for i in abci.o ads.o aspell.o astro.o charbuf.o com.o cordic.o curses.o \
    dcastro.o double.o fastmath.o fractals.o gmp.o iconv.o interp.o \
    luasys.o miniz.o minizip.o moon.o mpfr.o net.o phones.o \
    phq.o skycrane.o sqlite.o sqlite3.o strhash.o sunriset.o \
    strmap.o testlib.o xls.o zx.o mapm.o gdi.o ival.o
do
  if [ -f "$i" ]; then
    rm "$i"
  fi
done

printf "Compiling abci ... "
gcc $OPTIONS -o abci.so abci.c
strip abci.so
mv -f abci.so $EXPORTTO
printf "done.\n"

printf "Compiling ADS ... "
gcc -O2 $MYFLAGS -fpic -c -o vecoff64.o vecoff64.c
gcc -O2 $MYFLAGS -fpic -c -o ads.o ads.c
gcc $OPTIONS -fpic -o ads.so ads.o vecoff64.o
rm -f ads.o vecoff64.o
strip ads.so
mv -f ads.so $EXPORTTO
printf "done.\n"

printf "Compiling aspell ... "
ASPELL_INCLUDES="-I/usr/local/include -I../src"
ASPELL_LIBS="-Wl,-Bstatic -L/usr/local/lib -laspell -Wl,-Bdynamic -lstdc++ -lm"
gcc $MYFLAGS $ASPELL_INCLUDES -c -o aspell.o aspell.c
gcc -shared $MYFLAGS -o aspell.so aspell.o $ASPELL_LIBS
rm -f aspell.o
mv -f aspell.so $EXPORTTO
printf "done.\n"

printf "Compiling astro ... "
gcc -O2 $MYFLAGS -fpic -c -o astro.o astro.c
gcc -O2 $MYFLAGS -fpic -c -o sunriset.o sunriset.c
gcc -O2 $MYFLAGS -fpic -c -o moon.o moon.c
gcc -O2 $MYFLAGS -fpic -c -o dcastro.o dcastro.c
gcc $OPTIONS -fpic -o astro.so astro.o sunriset.o moon.o dcastro.o
rm -f astro.o sunriset.o moon.o dcastro.o
strip astro.so
mv -f astro.so $EXPORTTO
printf "done.\n"

printf "Compiling com ... "
gcc -O2 -DPLUS $MYFLAGS -fpic -c -o charbuf.o charbuf.c
gcc -O2 $MYFLAGS -fpic -c -o luasys.o luasys.c
gcc -O2 $MYFLAGS -fpic -c -o com.o com.c
gcc $OPTIONS -fpic -o com.so com.o charbuf.o luasys.o
rm -f com.o charbuf.o luasys.o
strip com.so
mv -f com.so $EXPORTTO
printf "done.\n"

printf "Compiling cordic ... "
gcc $OPTIONS -o cordic.so cordic.c
strip cordic.so
mv -f cordic.so $EXPORTTO
printf "done.\n"

printf "Compiling curses ... "
gcc $OPTIONS -o curses.so curses.c -lncurses
strip curses.so
mv -f curses.so $EXPORTTO
printf "done.\n"

printf "Compiling double ... "
gcc $OPTIONS -o double.so double.c
strip double.so
mv -f double.so $EXPORTTO
printf "done.\n"

printf "Compiling fastmath ... "
gcc $OPTIONS -Wno-strict-aliasing -o fastmath.so fastmath.c
strip fastmath.so
mv -f fastmath.so $EXPORTTO
printf "done.\n"

printf "Compiling fractals ... "
gcc $OPTIONS -o fractals.so fractals.c
strip fractals.so
mv -f fractals.so $EXPORTTO
printf "done.\n"

printf "Compiling gdi ... "
gcc $OPTIONS -I../ports/g2agena/src -I/usr/local/include \
  -DLINUX=1 -DDO_PS=1 -DDO_FIG=1 -DDO_X11=1 -DDO_XDBE=1 -DDO_GD=1 -DDO_GIF=1 \
  -DSTDC_HEADERS=1 -DHAVE_SYS_TYPES_H=1 -DHAVE_SYS_STAT_H=1 -DHAVE_STDLIB_H=1 \
  -DHAVE_STRING_H=1 -DHAVE_MEMORY_H=1 -DHAVE_STRINGS_H=1 -DHAVE_INTTYPES_H=1 \
  -DHAVE_STDINT_H=1 -DHAVE_UNISTD_H=1 -DHAVE_LIMITS_H=1 \
  -o gdi.so gdi.c \
  /usr/local/lib/libg2.a /usr/local/lib/libgd.a \
  /usr/local/lib/libpng16.a /usr/local/lib/libjpeg.a /usr/local/lib/libz.a \
  -lX11 -lXext -lm
strip gdi.so
mv -f gdi.so $EXPORTTO
printf "done.\n"

printf "Compiling gmp ... "
gcc $OPTIONS -o gmp.so gmp.c -lgmp
strip gmp.so
mv -f gmp.so $EXPORTTO
printf "done.\n"

printf "Compiling gzip ... "
gcc $OPTIONS -o gzip.so gzip.c -lz
strip gzip.so
mv -f gzip.so $EXPORTTO
printf "done.\n"

printf "Compiling iconv ... "
gcc $OPTIONS -o iconv.so iconv.c
strip iconv.so
mv -f iconv.so $EXPORTTO
printf "done.\n"

printf "Compiling ival ... "
gcc $OPTIONS -std=c99 -I../ports/ival/src -o ival.so ival.c ../ports/ival/src/fi_lib.a -lm
strip ival.so
mv -f ival.so $EXPORTTO
printf "done.\n"

printf "Compiling mapm ... "
gcc $OPTIONS -I../ports/mapm_4.9.5 -o mapm.so mapm.c ../ports/mapm_4.9.5/libmapm.a -lm
strip mapm.so
mv -f mapm.so $EXPORTTO
printf "done.\n"

printf "Compiling minizip ... "
gcc $OPTIONS -o minizip.so minizip.c miniz.c
strip minizip.so
mv -f minizip.so $EXPORTTO
printf "done.\n"

printf "Compiling mpfr ... "
gcc $OPTIONS -o mpfr.so mpfr.c -lmpfr -lgmp
strip mpfr.so
mv -f mpfr.so $EXPORTTO
printf "done.\n"

printf "Compiling net ... "
gcc $OPTIONS -shared -fPIC -o net.so net.c
strip net.so
mv -f net.so $EXPORTTO
printf "done.\n"

printf "Compiling phones ... "
gcc $OPTIONS -o phones.so phones.c
strip phones.so
mv -f phones.so $EXPORTTO
printf "done.\n"

printf "Compiling skycrane ... "
gcc $OPTIONS -o skycrane.so skycrane.c
strip skycrane.so
mv -f skycrane.so $EXPORTTO
printf "done.\n"

mkdir -p .cache
printf "Compiling sqlite ... "
if [ ! -f .cache/libsqlite3_static.o ] || [ -n "$(find sqlite3.c -prune -newer .cache/libsqlite3_static.o 2>/dev/null)" ]; then
  gcc -O2 -fPIC -c sqlite3.c -o .cache/libsqlite3_static.o
fi
gcc $OPTIONS -o sqlite.so sqlite.c .cache/libsqlite3_static.o
strip sqlite.so
mv -f sqlite.so "$EXPORTTO"
printf "done.\n"

printf "Compiling strhash ... "
gcc $OPTIONS -o strhash.so strhash.c
strip strhash.so
mv -f strhash.so $EXPORTTO
printf "done.\n"

printf "Compiling strmap ... "
gcc $OPTIONS -o strmap.so strmap.c
strip strmap.so
mv -f strmap.so $EXPORTTO
printf "done.\n"

printf "Compiling testlib ... "
gcc $OPTIONS -o testlib.so testlib.c
strip testlib.so
mv -f testlib.so $EXPORTTO
printf "done.\n"

#printf "Compiling xls ... "
#gcc $OPTIONS -w -o xls.so xls.c -I/usr/local/include -I/usr/local/include/xlslib -L/usr/local/lib \
#  -Wl,-Bstatic -lxls -lxlsxio_read -lxlsxio_write -lxlsreader -lzip -Wl,-Bdynamic -lexpat -lz -lstdc++ -lm
#strip xls.so
#mv -f xls.so $EXPORTTO
#printf "done.\n"

printf "Compiling xls ... "
if [ "$(uname -m)" = "i686" ] || [ "$(uname -m)" = "i386" ]; then
  XLS_ZIP_LIB="-lminizip"
else
  XLS_ZIP_LIB="-lzip"
fi
gcc $OPTIONS -w -o xls.so xls.c -I/usr/local/include -I/usr/local/include/xlslib -L/usr/local/lib \
  -Wl,-Bstatic -lxls -lxlsxio_read -lxlsxio_write -lxlsreader $XLS_ZIP_LIB -Wl,-Bdynamic -lexpat -lz -lstdc++ -lm
strip xls.so
mv -f xls.so $EXPORTTO
printf "done.\n"

printf "Compiling zx ... "
gcc $OPTIONS -o zx.so zx.c
strip zx.so
mv -f zx.so $EXPORTTO
printf "done.\n"

echo Installing all libraries into /lib folder ...
echo All done.

