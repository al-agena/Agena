#!/bin/sh
# compile and install script for the plus package for Raspberry Pi (ARM64)
# execute this batch file in the .../agena/src folder by typing:
# sh makeplusraspi.sh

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

DEB_TRIPLET=$(dpkg-architecture -q DEB_HOST_MULTIARCH 2>/dev/null)
if [ -z "$DEB_TRIPLET" ]; then
  DEB_TRIPLET=$(gcc -dumpmachine 2>/dev/null)
fi

if [ -f "/usr/local/lib/libexpat.a" ]; then
  EXPAT_LIB="/usr/local/lib/libexpat.a"
elif [ -n "$DEB_TRIPLET" ] && [ -f "/usr/lib/$DEB_TRIPLET/libexpat.a" ]; then
  EXPAT_LIB="/usr/lib/$DEB_TRIPLET/libexpat.a"
else
  EXPAT_LIB="-lexpat"
fi

if [ -f "/usr/local/lib/libiconv.a" ]; then
  ICONV_LIB="/usr/local/lib/libiconv.a"
else
  ICONV_LIB=""
fi

ARCH=$(uname -m)
CACHE_DIR=".obj_cache/$ARCH"
mkdir -p "$CACHE_DIR"

compile_cached() {
  if [ $# -lt 4 ]; then
    printf "\nError in compile_cached: Expected at least 4 arguments\n" >&2
    exit 1
  fi
  TARGET="$1"
  CFLAGS="$2"
  WORKDIR="$3"
  shift 3
  SRCS="$*"
  SAFE_NAME=$(printf "%s_%s" "$WORKDIR" "$TARGET" | tr '/' '_')
  HASH_FILE="$CACHE_DIR/$SAFE_NAME.md5"
  CURRENT_HASH=$(
    (
      cd "$WORKDIR" || exit 1
      printf "%s\n" "$CFLAGS"
      gcc $CFLAGS -E $SRCS
    ) | md5sum | cut -d' ' -f1
  )
  OLD_HASH=""
  [ -f "$HASH_FILE" ] && OLD_HASH=$(cat "$HASH_FILE")
  if [ ! -f "$WORKDIR/$TARGET" ] || [ "$CURRENT_HASH" != "$OLD_HASH" ]; then
    case "$TARGET" in
      *.a)
        (
          cd "$WORKDIR" || exit 1
          rm -f *.o "$TARGET"
          gcc $CFLAGS -c $SRCS || exit 1
          ar rcs "$TARGET" *.o || exit 1
          rm -f *.o
        ) || exit 1
        ;;
      *)
        (
          cd "$WORKDIR" || exit 1
          gcc $CFLAGS -c -o "$TARGET" $SRCS || exit 1
        ) || exit 1
        ;;
    esac
    printf "%s\n" "$CURRENT_HASH" > "$HASH_FILE"
  fi
}

export OPTIONS="-DLUA_USE_LINUX -DLUA_RASPI_STRETCH -DRASPIPI -Wall -O2 -g -shared -fgnu89-inline -fPIC -static-libgcc -I../src -L../src"
export MYFLAGS="-fgnu89-inline -fPIC"
export EXPORTTO="../lib"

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
ASPELL_LIBS="/usr/local/lib/libaspell.a -lstdc++ -static-libgcc -lm"
gcc $MYFLAGS $ASPELL_INCLUDES -c -o aspell.o aspell.c
gcc -shared $MYFLAGS -o aspell.so aspell.o $ASPELL_LIBS
rm -f aspell.o
strip aspell.so
mv -f aspell.so $EXPORTTO
printf "done.\n"

ASTRO_CFLAGS="-O2 $MYFLAGS -fpic"
printf "Compiling astro ... "
compile_cached "$CACHE_DIR/sunriset.o" "$ASTRO_CFLAGS" "." sunriset.c
compile_cached "$CACHE_DIR/moon.o" "$ASTRO_CFLAGS" "." moon.c
compile_cached "$CACHE_DIR/dcastro.o" "$ASTRO_CFLAGS" "." dcastro.c
gcc $ASTRO_CFLAGS -c -o astro.o astro.c || exit 1
gcc $OPTIONS -fpic -o astro.so astro.o "$CACHE_DIR/sunriset.o" "$CACHE_DIR/moon.o" "$CACHE_DIR/dcastro.o" || exit 1
rm -f astro.o
strip astro.so || exit 1
mv -f astro.so "$EXPORTTO" || exit 1
printf "done.\n"

printf "Compiling com ... "
compile_cached "$CACHE_DIR/charbuf.o" "-O2 -DPLUS $MYFLAGS -fpic" "." charbuf.c
compile_cached "$CACHE_DIR/luasys.o" "-O2 $MYFLAGS -fpic" "." luasys.c
gcc -O2 $MYFLAGS -fpic -c -o com.o com.c || exit 1
gcc $OPTIONS -fpic -o com.so com.o "$CACHE_DIR/charbuf.o" "$CACHE_DIR/luasys.o" || exit 1
rm -f com.o
strip com.so || exit 1
mv -f com.so "$EXPORTTO" || exit 1
printf "done.\n"

printf "Compiling cordic ... "
gcc $OPTIONS -o cordic.so cordic.c
strip cordic.so
mv -f cordic.so $EXPORTTO
printf "done.\n"

printf "Compiling curses ... "
gcc $OPTIONS -o curses.so curses.c -lncurses -ltinfo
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
  /usr/local/lib/libpng.a /usr/local/lib/libjpeg.a /usr/local/lib/libz.a \
  -lX11 -lXext -lm
strip gdi.so
mv -f gdi.so $EXPORTTO
printf "done.\n"

printf "Compiling gmp ... "
gcc $OPTIONS -I/usr/local/include -o gmp.so gmp.c /usr/local/lib/libgmp.a
strip gmp.so
mv -f gmp.so $EXPORTTO
printf "done.\n"

printf "Compiling gzip ... "
gcc $OPTIONS -I/usr/local/include -o gzip.so gzip.c /usr/local/lib/libz.a
strip gzip.so
mv -f gzip.so $EXPORTTO
printf "done.\n"

printf "Compiling iconv ... "
gcc $OPTIONS -I/usr/local/include -o iconv.so iconv.c /usr/local/lib/libiconv.a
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
compile_cached "$CACHE_DIR/miniz.o" "-O2 $MYFLAGS -fpic" "." miniz.c
gcc $OPTIONS -o minizip.so minizip.c "$CACHE_DIR/miniz.o" || exit 1
strip minizip.so || exit 1
mv -f minizip.so "$EXPORTTO" || exit 1
printf "done.\n"

printf "Compiling mpfr ... "
gcc $OPTIONS -I/usr/local/include -o mpfr.so mpfr.c \
  /usr/local/lib/libmpfr.a /usr/local/lib/libgmp.a -lm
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

printf "Compiling sqlite ... "
compile_cached "$CACHE_DIR/libsqlite3_static.o" "-O2 -fPIC" "." sqlite3.c
gcc $OPTIONS -o sqlite.so sqlite.c "$CACHE_DIR/libsqlite3_static.o" || exit 1
strip sqlite.so || exit 1
mv -f sqlite.so "$EXPORTTO" || exit 1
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

printf "Compiling xls ... "
gcc $OPTIONS -w -o xls.so xls.c -I/usr/local/include -I/usr/local/include/xlslib \
  /usr/local/lib/libxls.a /usr/local/lib/libxlsxio_read.a /usr/local/lib/libxlsxio_write.a \
  /usr/local/lib/libxlsreader.a /usr/local/lib/libminizip.a \
  $ICONV_LIB "$EXPAT_LIB" /usr/local/lib/libz.a \
  -lstdc++ -static-libgcc -lm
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
