#! /bin/sh
# compile-and-install skript for the plus package on Mac OS X 10.4 or later
# execute this batch file in the .../agena/src folder by typing:
# sh makeplusmacosx.sh
# linking and stripping do not work here

export OPTIONS1="-O2 -g -DNOINLINE -fno-common -c -force_cpusubtype_ALL -mmacosx-version-min=10.4"
export OPTIONS2="-DNOINLINE -bundle -undefined dynamic_lookup -force_cpusubtype_ALL -mmacosx-version-min=10.4"
export DDMATHFLAGS="-fno-builtin -ffloat-store -fno-unsafe-math-optimizations"

#export OPTIONS1="-O2 -g -fno-common -c -force_cpusubtype_ALL -mmacosx-version-min=10.4 -arch i386 -arch ppc -arch ppc64"
#export OPTIONS2="-bundle -undefined dynamic_lookup -force_cpusubtype_ALL -mmacosx-version-min=10.4 -arch i386 -arch ppc -arch ppc64"

export EXPORTTO="../lib"

SRC_DIR="$(pwd)"
ROOT_DIR="$(cd .. && pwd)"
PORTS_DIR="$ROOT_DIR/ports"
CACHE_DIR="$ROOT_DIR/.cache"
EXPORTTO="$ROOT_DIR/lib"

mkdir -p "$CACHE_DIR" "$EXPORTTO"

# delete *.o files not deleted by make clean
for i in xls.o abci.o ads.o aspell.o astro.o charbuf.o com.o cordic.o \
	curses.o dcastro.o double.o fastmath.o fractals.o gmp.o iconv.o \
	interp.o luasys.o miniz.o minizip.o moon.o mpfr.o net.o phq.o \
	skycrane.o sqlite.o sqlite3.o sunriset.o testlib.o zx.o \
	strhash.o strmap.o phones.o
do
  if [ -f "$i" ]; then
    rm "$i"
  fi
done

printf "Compiling abci ... "
gcc $OPTIONS1 -o abci.o abci.c
gcc $OPTIONS2 -o abci.so abci.o
rm -f abci.o
mv -f abci.so $EXPORTTO
printf "done.\n"

printf "Compiling ADS ... "
gcc $OPTIONS1 -o vecoff64.o vecoff64.c
gcc $OPTIONS1 -o ads.o ads.c
gcc $OPTIONS2 -o ads.so ads.o vecoff64.o
rm -f ads.o vecoff64.o
mv -f ads.so $EXPORTTO
printf "done.\n"

printf "Compiling aspell ... "
ASPELL_INC="-I/usr/local/include -I../src"
ASPELL_STATIC="-Wl,-all_load /usr/local/lib/libaspell.a -lstdc++ -lm"
gcc $OPTIONS1 $ASPELL_INC -o aspell.o aspell.c
gcc $OPTIONS2 -o aspell.so aspell.o $ASPELL_STATIC
rm -f aspell.o
mv -f aspell.so $EXPORTTO
printf "done.\n"

printf "Compiling astro ... "

for mod in moon sunriset dcastro; do
  if [ ! -f "$CACHE_DIR/$mod.o" ] || [ "$SRC_DIR/$mod.c" -nt "$CACHE_DIR/$mod.o" ]; then
    gcc $OPTIONS1 -c "$SRC_DIR/$mod.c" -o "$CACHE_DIR/$mod.o"
  fi
done
gcc $OPTIONS1 -c "$SRC_DIR/astro.c" -o "$SRC_DIR/astro.o"
gcc $OPTIONS2 -o "$EXPORTTO/astro.so" "$SRC_DIR/astro.o" "$CACHE_DIR/moon.o" "$CACHE_DIR/sunriset.o" "$CACHE_DIR/dcastro.o"
rm -f "$SRC_DIR/astro.o"
printf "done.\n"

printf "Compiling com ... "
gcc $OPTIONS1 -DPLUS -o charbuf.o charbuf.c
gcc $OPTIONS1 -o luasys.o luasys.c
gcc $OPTIONS1 -o com.o com.c
gcc $OPTIONS2 -o com.so com.o luasys.o charbuf.o
rm -f com.o luasys.o charbuf.o
mv -f com.so $EXPORTTO
printf "done.\n"

printf "Compiling cordic ... "
gcc $OPTIONS1 -o cordic.o cordic.c
gcc $OPTIONS2 -o cordic.so cordic.o
rm -f cordic.o
mv -f cordic.so $EXPORTTO
printf "done.\n"

printf "Compiling curses ... "
gcc $OPTIONS1 -o curses.o curses.c
gcc $OPTIONS2 -o curses.so curses.o -lncurses
rm -f curses.o
mv -f curses.so $EXPORTTO
printf "done.\n"

printf "Compiling double ... "
gcc $OPTIONS1 -o double.o double.c
gcc $OPTIONS2 -o double.so double.o
rm -f double.o
mv -f double.so $EXPORTTO
printf "done.\n"

printf "Compiling fastmath ... "
gcc $OPTIONS1 -Wno-strict-aliasing -o fastmath.o fastmath.c
gcc $OPTIONS2 -Wno-strict-aliasing -o fastmath.so fastmath.o
rm -f fastmath.o
mv -f fastmath.so $EXPORTTO
printf "done.\n"

printf "Compiling fractals ... "
gcc $OPTIONS1 -o fractals.o fractals.c
gcc $OPTIONS2 -o fractals.so fractals.o
rm -f fractals.o
mv -f fractals.so $EXPORTTO
printf "done.\n"

printf "Compiling gmp ... "
gcc $OPTIONS1 -I/usr/local/include -c gmp.c -o gmp.o
gcc $OPTIONS2 -o gmp.so gmp.o /usr/local/lib/libgmp.a
rm -f gmp.o
mv -f gmp.so "$EXPORTTO"
printf "done.\n"

printf "Compiling gzip ... "
if [ ! -f "$CACHE_DIR/libz.a" ] || [ -n "$(find "$PORTS_DIR/zlib-1.3.2" \( -name '*.c' -o -name '*.h' \) -newer "$CACHE_DIR/libz.a" 2>/dev/null)" ]; then
  (
    cd "$PORTS_DIR/zlib-1.3.2" || exit 1
    make clean >/dev/null 2>&1
    chmod a+x ./configure
    CFLAGS="$OPTIONS1" ./configure --static >/dev/null && make >/dev/null
    cp -f libz.a "$CACHE_DIR/libz.a"
  )
fi
gcc $OPTIONS1 -I"$PORTS_DIR/zlib-1.3.2" -c -o "$SRC_DIR/gzip.o" "$SRC_DIR/gzip.c"
gcc $OPTIONS2 -o "$EXPORTTO/gzip.so" "$SRC_DIR/gzip.o" "$CACHE_DIR/libz.a"
rm -f "$SRC_DIR/gzip.o"
printf "done.\n"

# build libiconv-1.19 on Mac OS X statically with the following statement in the `ports` folder:
# ./configure --prefix=/usr/local --disable-nls --enable-static --disable-shared --host=i386-apple-darwin10
printf "Compiling iconv ... "
# then refer to the *.a file there
ICONV_STATIC="../ports/libiconv-1.19/lib/.libs/libiconv.a"
ICONV_INC="-I../ports/libiconv-1.19/lib/include"
gcc $OPTIONS1  $ICONV_INC iconv.c -o iconv.o
gcc $OPTIONS2 -o iconv.so iconv.o $ICONV_STATIC
rm -f iconv.o
mv -f iconv.so $EXPORTTO
printf "done.\n"

printf "Compiling ival ... "
if [ ! -f "$CACHE_DIR/fi_lib.a" ] || [ -n "$(find "$PORTS_DIR/ival/src" \( -name '*.c' -o -name '*.h' \) -newer "$CACHE_DIR/fi_lib.a" 2>/dev/null)" ]; then
  (
    cd "$PORTS_DIR/ival" || exit 1
    make -C src clean >/dev/null 2>&1
    make -C src >/dev/null
    cp -f src/fi_lib.a "$CACHE_DIR/fi_lib.a"
  )
fi
gcc -std=c99 -Wall -Wextra -Wfatal-errors -O2 -fPIC -DNOINLINE \
  -I"$SRC_DIR" -I"$PORTS_DIR/ival/src" -L"$SRC_DIR" \
  -o "$EXPORTTO/ival.so" -bundle -undefined dynamic_lookup \
  "$SRC_DIR/ival.c" "$CACHE_DIR/fi_lib.a" -lagena -lm
printf "done.\n"

printf "Compiling mapm ... "
if [ ! -f "$CACHE_DIR/libmapm.a" ] || [ -n "$(find "$PORTS_DIR/mapm_4.9.5" \( -name '*.c' -o -name '*.h' \) -newer "$CACHE_DIR/libmapm.a" 2>/dev/null)" ]; then
  (
    cd "$PORTS_DIR/mapm_4.9.5" || exit 1
    make -f makefile.osx clean >/dev/null 2>&1
    make -f makefile.osx >/dev/null
    cp -f libmapm.a "$CACHE_DIR/libmapm.a"
  )
fi
gcc -I"$SRC_DIR" -I"$PORTS_DIR/mapm_4.9.5" -ansi -pedantic -Wall -O2 -DNOINLINE -std=c99 \
  -c -o "$SRC_DIR/mapm.o" "$SRC_DIR/mapm.c"
gcc -bundle -undefined dynamic_lookup -force_cpusubtype_ALL -mmacosx-version-min=10.4 \
  -fpic -o "$EXPORTTO/mapm.so" "$SRC_DIR/mapm.o" "$CACHE_DIR/libmapm.a"
rm -f "$SRC_DIR/mapm.o"
printf "done.\n"

printf "Compiling minizip ... "
gcc $OPTIONS1 -c -o miniz.o miniz.c
gcc $OPTIONS1 -c -o minizip.o minizip.c
gcc $OPTIONS2 -o minizip.so minizip.o miniz.o
rm -f miniz.o
mv -f minizip.so $EXPORTTO
printf "done.\n"

printf "Compiling mpfr ... "
gcc $OPTIONS1 -I/usr/local/include -c mpfr.c -o mpfr.o
gcc $OPTIONS2 -o mpfr.so mpfr.o /usr/local/lib/libmpfr.a /usr/local/lib/libgmp.a
rm -f mpfr.o
mv -f mpfr.so "$EXPORTTO"
printf "done.\n"

printf "Compiling net ... "
gcc $OPTIONS1 -o net.o net.c
gcc $OPTIONS2 -o net.so net.o
rm -f net.o
mv -f net.so $EXPORTTO
printf "done.\n"

printf "Compiling phones ... "
gcc $OPTIONS1 -o phones.o phones.c
gcc $OPTIONS2 -o phones.so phones.o
rm -f phones.o
mv -f phones.so $EXPORTTO
printf "done.\n"

printf "Compiling skycrane ... "
gcc $OPTIONS1 -o skycrane.o skycrane.c
gcc $OPTIONS2 -o skycrane.so skycrane.o
rm -f skycrane.o
mv -f skycrane.so $EXPORTTO
printf "done.\n"

printf "Compiling sqlite ... "
if [ ! -f "$CACHE_DIR/sqlite3.o" ] || [ "$SRC_DIR/sqlite3.c" -nt "$CACHE_DIR/sqlite3.o" ]; then
  gcc $OPTIONS1 -c -o "$CACHE_DIR/sqlite3.o" "$SRC_DIR/sqlite3.c"
fi
gcc $OPTIONS1 -c -o "$SRC_DIR/sqlite.o" "$SRC_DIR/sqlite.c"
gcc $OPTIONS2 -o "$EXPORTTO/sqlite.so" "$SRC_DIR/sqlite.o" "$CACHE_DIR/sqlite3.o"
rm -f "$SRC_DIR/sqlite.o"
printf "done.\n"

printf "Compiling strhash ... "
gcc $OPTIONS1 -o strhash.o strhash.c
gcc $OPTIONS2 -o strhash.so strhash.o
rm -f strhash.o
mv -f strhash.so $EXPORTTO
printf "done.\n"

printf "Compiling strmap ... "
gcc $OPTIONS1 -o strmap.o strmap.c
gcc $OPTIONS2 -o strmap.so strmap.o
rm -f strmap.o
mv -f strmap.so $EXPORTTO
printf "done.\n"

printf "Compiling testlib ... "
gcc $OPTIONS1 -o testlib.o testlib.c
gcc $OPTIONS2 -o testlib.so testlib.o
rm -f testlib.o
mv -f testlib.so $EXPORTTO
printf "done.\n"

printf "Compiling xls ... "
XLS_INC="-I/usr/local/include -I/usr/local/include/xlslib -I../src"
XLS_LIBS="/usr/local/lib/libxls.a /usr/local/lib/libxlsreader.a /usr/local/lib/libxlsxio_read.a /usr/local/lib/libxlsxio_write.a /usr/local/lib/libexpat.a /usr/lib/libz.dylib /usr/lib/libiconv.dylib -lstdc++ -lm"
gcc $OPTIONS1 $XLS_INC -o xls.o xls.c
gcc $OPTIONS2 -o xls.so xls.o $XLS_LIBS
rm -f xls.o
mv -f xls.so $EXPORTTO
printf "done.\n"

printf "Compiling zx ... "
gcc $OPTIONS1 -o zx.o zx.c
gcc $OPTIONS2 -o zx.so zx.o
rm -f zx.o
mv -f zx.so $EXPORTTO
printf "done.\n"

echo Installing all libraries into /lib folder ...
echo All done.
