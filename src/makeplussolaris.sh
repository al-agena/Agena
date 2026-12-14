#! /bin/sh
# Compile and install skript for the plus package for Solaris 10 (Sparc and x86)
#
# Execute this batch file in the .../agena/src folder by typing:
# sh makeplussolaris.sh
#
# Note that libgcc_s.so and libgcc_s.so.1 must exist in /usr/lib and
# /usr/local/lib so that the modules can be used.

# delete *.o files not deleted by make clean
for i in abci.o ads.o aspell.o astro.o com.o cordic.o curses.o \
    dcastro.o double.o fastmath.o fractals.o gmp.o iconv.o \
    luasys.o miniz.o minizip.o moon.o mpfr.o net.o phq.o \
    skycrane.o sqlite.o sqlite3.o strhash.o strmap.o sunriset.o \
    testlib.o xls.o zx.o
do
  if [ -f "$i" ]; then
    rm "$i"
  fi
done

OPTIONS="-O3 -fPIC -Wno-attributes -fgnu89-inline"
OPTFINAL="-O3 -shared -fPIC -static-libgcc"

CACHE_DIR=".obj_cache"
mkdir -p "$CACHE_DIR"

# Synopsis: compile_cached <target file> "<compiler flags>" "working directory>" <source file(s) ...>
compile_cached() {
  if [ $# -lt 4 ]; then
    printf "\nFehler in compile_cached: Mindestens 4 Argumente erwartet\n" >&2
    exit 1
  fi
  TARGET="$1"
  CFLAGS="$2"
  WORKDIR="$3"
  shift 3
  SRCS="$*"
  SAFE_NAME=`printf "%s_%s" "$WORKDIR" "$TARGET" | tr '/' '_'`
  HASH_FILE="$CACHE_DIR/$SAFE_NAME.md5"
  CURRENT_HASH=`(
    cd "$WORKDIR" || exit 1
    printf "%s\n" "$CFLAGS"
    gcc $CFLAGS -E $SRCS
  ) | /usr/bin/digest -a md5`
  OLD_HASH=""
  [ -f "$HASH_FILE" ] && OLD_HASH=`cat "$HASH_FILE"`
  # HIER WAR DER FEHLER: Prüfung muss gegen "$WORKDIR/$TARGET" erfolgen!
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

printf "Compiling abci ... "
gcc $OPTIONS -c -o abci.o abci.c
gcc $OPTFINAL -o abci.so abci.o
rm -f abci.o
printf "done.\n"

printf "Compiling ADS ... "
gcc $OPTIONS -c -o ads.o ads.c
gcc $OPTIONS -c -o vecoff64.o vecoff64.c
gcc $OPTFINAL -o ads.so ads.o
rm -f vecoff64.o ads.o
printf "done.\n"

printf "Compiling aspell ... "
ASPELL_INCLUDES="-I/usr/local/include -I/export/home/proglang/agena/src"
ASPELL_LIBS="-Wl,-Bstatic -L/usr/local/lib -laspell -Wl,-Bdynamic -lm"
gcc $OPTIONS $ASPELL_INCLUDES -c -o aspell.o aspell.c
g++ -O3 -shared -fPIC -static-libgcc -static-libstdc++ -o aspell.so aspell.o $ASPELL_LIBS
rm -f aspell.o
printf "done.\n"

printf "Compiling astro ... "
gcc $OPTIONS -c -o astro.o astro.c || exit 1
compile_cached "$CACHE_DIR/moon.o" "$OPTIONS" "." moon.c
compile_cached "$CACHE_DIR/sunriset.o" "$OPTIONS" "." sunriset.c
compile_cached "$CACHE_DIR/dcastro.o" "$OPTIONS" "." dcastro.c
gcc $OPTFINAL -o astro.so astro.o "$CACHE_DIR/sunriset.o" "$CACHE_DIR/moon.o" "$CACHE_DIR/dcastro.o" || exit 1
rm -f astro.o
printf "done.\n"

printf "Compiling com ... "
compile_cached "$CACHE_DIR/charbuf.o" "$OPTIONS -DPLUS" "." charbuf.c
compile_cached "$CACHE_DIR/luasys.o" "$OPTIONS" "." luasys.c
gcc $OPTIONS -c -o com.o com.c || exit 1
gcc $OPTFINAL -o com.so com.o "$CACHE_DIR/charbuf.o" "$CACHE_DIR/luasys.o" || exit 1
rm -f com.o
printf "done.\n"

printf "Compiling cordic ... "
gcc $OPTIONS -c -o cordic.o cordic.c
gcc $OPTFINAL -o cordic.so cordic.o
rm -f cordic.o
printf "done.\n"

# ncurses 5.0, 5.9 and 6.1 do not compile in Solaris, so use curses.
printf "Compiling curses ... "
gcc $OPTIONS -Wno-discarded-qualifiers -std=c99 -lcurses -c -o curses.o curses.c
gcc $OPTFINAL -std=c99 -lcurses -o curses.so curses.o
rm -f curses.o
printf "done.\n"

printf "Compiling double ... "
gcc $OPTIONS -c -o double.o double.c
gcc $OPTFINAL -o double.so double.o
rm -f double.o
printf "done.\n"

printf "Compiling fastmath ... "
gcc $OPTIONS -Wno-strict-aliasing -c -o fastmath.o fastmath.c
gcc $OPTFINAL -Wno-strict-aliasing -o fastmath.so fastmath.o
rm -f fastmath.o
printf "done.\n"

printf "Compiling fractals ... "
gcc $OPTIONS -c -o fractals.o fractals.c
gcc $OPTFINAL -o fractals.so fractals.o
rm -f fractals.o
printf "done.\n"

printf "Compiling gdi ... "
G2_DIR="../ports/g2agena"
GD_DIR="../ports/libgd-2.3.3"
GDI_INCS="-I. -I$G2_DIR/src -I$G2_DIR/src/X11 -I$G2_DIR/src/PS -I$G2_DIR/src/Win32 \
-I$G2_DIR/src/GD -I$G2_DIR/src/FIG -I$GD_DIR/src -I/usr/openwin/include -I/usr/local/include"
GDI_DEFS="-DUNIX=1 -DDO_PS=1 -DDO_FIG=1 -DDO_X11=1 -DDO_XDBE=1 -DDO_GD=1 -DDO_GIF=1 \
-DSTDC_HEADERS=1 -DHAVE_SYS_TYPES_H=1 -DHAVE_SYS_STAT_H=1 -DHAVE_STDLIB_H=1 \
-DHAVE_STRING_H=1 -DHAVE_MEMORY_H=1 -DHAVE_STRINGS_H=1 -DHAVE_INTTYPES_H=1 \
-DHAVE_STDINT_H=1 -DHAVE_UNISTD_H=1 -DHAVE_LIMITS_H=1"
G2_HASH_FILE="$CACHE_DIR/libg2.a.md5"
if [ ! -f "$G2_DIR/src/g2_config.h" ]; then
  (
    cd "$G2_DIR" || exit 1
    chmod a+x ./configure
    ./configure >/dev/null 2>&1 || exit 1
  ) || exit 1
fi
G2_CURRENT_HASH=`(
  cd "$G2_DIR" || exit 1
  printf "%s %s\n" "$OPTIONS" "$GDI_DEFS"
  cat src/*.c src/*.h src/X11/*.c src/X11/*.h src/PS/*.c src/PS/*.h \
      src/GD/*.c src/GD/*.h src/FIG/*.c src/FIG/*.h 2>/dev/null
) | /usr/bin/digest -a md5`
G2_OLD_HASH=""
[ -f "$G2_HASH_FILE" ] && G2_OLD_HASH=`cat "$G2_HASH_FILE"`
if [ ! -f "$G2_DIR/libg2.a" ] || [ "$G2_CURRENT_HASH" != "$G2_OLD_HASH" ]; then
  (
    cd "$G2_DIR" || exit 1
    rm -f libg2.a src/*.o src/*/*.o
    G2_CFLAGS="$OPTIONS -I`pwd`/src -I`pwd`/src/X11 -I`pwd`/src/PS -I`pwd`/src/Win32 -I`pwd`/src/GD -I`pwd`/src/FIG -I`pwd`/../libgd-2.3.3/src -I/usr/openwin/include -I/usr/local/include $GDI_DEFS"
    for d in src src/X11 src/PS src/GD src/FIG; do
      if [ -d "$d" ]; then
        ( cd "$d" && gcc $G2_CFLAGS -c *.c ) || exit 1
      fi
    done
    ar rcs libg2.a src/*.o src/X11/*.o src/PS/*.o src/GD/*.o src/FIG/*.o || exit 1
    rm -f src/*.o src/*/*.o
  ) || exit 1
  printf "%s\n" "$G2_CURRENT_HASH" > "$G2_HASH_FILE"
fi
GDI_LIBS="$G2_DIR/libg2.a -L/usr/openwin/lib -R/usr/openwin/lib \
-L/usr/local/lib -R/usr/local/lib -lgd -lX11 -lXext -lm"
gcc $OPTIONS $GDI_INCS $GDI_DEFS -c -o gdi.o "$G2_DIR/gdi/gdi.c" || exit 1
gcc $OPTFINAL -o gdi.so gdi.o $GDI_LIBS || exit 1
rm -f gdi.o
printf "done.\n"

printf "Compiling gmp ... "
gcc $OPTIONS -std=c99 -I/usr/local/include -c -o gmp.o gmp.c
gcc $OPTFINAL -o gmp.so gmp.o -L/usr/local/lib \
  -Wl,-B,static -lgmp \
  -Wl,-B,dynamic -static-libgcc -lm
rm -f gmp.o
printf "done.\n"

printf "Compiling gzip ... "
ZLIB_DIR="../ports/zlib-1.4"
ZLIB_OPTS="-O3 -fPIC -D_LARGEFILE64_SOURCE=1"
ZLIB_SRCS="adler32.c crc32.c deflate.c infback.c inffast.c inflate.c inftrees.c \
trees.c zutil.c compress.c uncompr.c gzclose.c gzlib.c gzread.c gzwrite.c"
[ -f "$ZLIB_DIR/zconf.h" ] || cp "$ZLIB_DIR/zconf.h.in" "$ZLIB_DIR/zconf.h" || exit 1
compile_cached "libz.a" "$ZLIB_OPTS" "$ZLIB_DIR" $ZLIB_SRCS
gcc $OPTIONS -fPIC -I"$ZLIB_DIR" -c -o gzip.o gzip.c || exit 1
gcc $OPTFINAL -o gzip.so gzip.o "$ZLIB_DIR/libz.a" -lm || exit 1
rm -f gzip.o
printf "done.\n"

printf "Compiling iconv ... "
gcc $OPTIONS -D__EXTENSIONS__ -c -o iconv.o iconv.c
gcc $OPTFINAL -o iconv.so iconv.o -lm
rm -f iconv.o
printf "done.\n"

printf "Compiling ival ... "
IVAL_DIR="../ports/ival/src"
IVALLIBS="$IVAL_DIR/fi_lib.a -L/usr/local/lib \
  -Wl,-B,static -lmpfr -lgmp \
  -Wl,-B,dynamic -static-libgcc -lm"
compile_cached "fi_lib.a" "$OPTIONS" "$IVAL_DIR" "*.c"
gcc $OPTIONS -I. -I"$IVAL_DIR" -I/usr/local/include -c -o ival.o ival.c || exit 1
gcc $OPTFINAL -o ival.so ival.o $IVALLIBS || exit 1
rm -f ival.o
printf "done.\n"

MAPM_DIR="../ports/mapm_4.9.5"
MAPM_OPTS="-O3 -fPIC -fno-strict-overflow -Wno-strict-overflow"
MAPM_SRCS="mapmhasn.c mapmhsin.c mapm_pow.c mapm_log.c mapm_lg2.c mapm_lg4.c \
mapm_exp.c mapm_lg3.c mapmasin.c mapmasn0.c mapm_sin.c mapm5sin.c mapmrsin.c \
mapm_cpi.c mapmsqrt.c mapmcbrt.c mapmgues.c mapmfact.c mapm_gcd.c mapmipwr.c \
mapmpwr2.c mapm_rnd.c mapm_flr.c mapm_fpf.c mapm_rcp.c mapmstck.c mapm_div.c \
mapm_mul.c mapmfmul.c mapm_fft.c mapm_add.c mapmistr.c mapm_set.c mapm_fam.c \
mapmutil.c mapmutl2.c mapmutl1.c mapmcnst.c"
printf "Compiling mapm ... "
compile_cached "libmapm.a" "$MAPM_OPTS" "$MAPM_DIR" $MAPM_SRCS
gcc -O3 -fPIC -Wno-attributes -fgnu89-inline -I. -I"$MAPM_DIR" -c -o mapm.o mapm.c || exit 1
gcc -O3 -shared -fPIC -o mapm.so mapm.o "$MAPM_DIR/libmapm.a" -lm || exit 1
rm -f mapm.o
printf "done.\n"

MINIZ_OPTS="$OPTIONS -DPCRE2_CODE_UNIT_WIDTH=8"
printf "Compiling minizip ... "
compile_cached "$CACHE_DIR/miniz.o" "$MINIZ_OPTS" "." miniz.c
gcc $MINIZ_OPTS -c -o minizip.o minizip.c || exit 1
gcc $OPTFINAL -o minizip.so minizip.o "$CACHE_DIR/miniz.o" || exit 1
rm -f minizip.o
printf "done.\n"

printf "Compiling mpfr ... "
gcc $OPTIONS $OPTFINAL -w -o mpfr.so mpfr.c -I/usr/local/include \
  -L/usr/local/lib \
  -Wl,-B,static -lmpfr -lgmp \
  -Wl,-B,dynamic -static-libgcc -lm
printf "done.\n"

printf "Compiling net ... "
gcc $OPTIONS -c -o net.o net.c
gcc $OPTFINAL -o net.so net.o -lsocket -lnsl
rm -f net.o
printf "done.\n"

printf "Compiling phones ... "
gcc $OPTIONS -c -o phones.o phones.c
gcc $OPTFINAL -o phones.so phones.o
rm -f phones.o
printf "done.\n"

printf "Compiling skycrane ... "
gcc $OPTIONS -c -o skycrane.o skycrane.c
gcc $OPTFINAL -o skycrane.so skycrane.o
rm -f skycrane.o
printf "done.\n"

SQLITE_OPTS="$OPTIONS -fPIC -DPCRE2_CODE_UNIT_WIDTH=8"
printf "Compiling sqlite ... "
compile_cached "$CACHE_DIR/sqlite3.o" "$SQLITE_OPTS" "." sqlite3.c
gcc $SQLITE_OPTS -c -o sqlite.o sqlite.c || exit 1
gcc $OPTFINAL -fPIC -o sqlite.so sqlite.o "$CACHE_DIR/sqlite3.o" -lpthread -ldl -lrt -lm || exit 1
rm -f sqlite.o
printf "done.\n"

printf "Compiling strhash ... "
gcc $OPTIONS -c -o strhash.o strhash.c
gcc $OPTFINAL -o strhash.so strhash.o
rm -f strhash.o
printf "done.\n"

printf "Compiling strmap ... "
gcc $OPTIONS -c -o strmap.o strmap.c
gcc $OPTFINAL -o strmap.so strmap.o
rm -f strmap.o
printf "done.\n"

printf "Compiling testlib ... "
gcc $OPTIONS -c -o testlib.o testlib.c
gcc $OPTFINAL -o testlib.so testlib.o
rm -f testlib.o
printf "done.\n"

printf "Compiling xls ... "
LIBSTDCXX=`gcc -print-file-name=libstdc++.a`
LIBGCCEH=`gcc -print-file-name=libgcc_eh.a`
gcc $OPTIONS $OPTFINAL -w -o xls.so xls.c -I/usr/local/include -I/usr/local/include/xlslib \
	-L/usr/local/lib \
	-Wl,-B,static \
	-lxls -lxlsxio_read -lxlsxio_write -lxlsreader -lexpat ../ports/zlib-1.4/libz.a \
	"$LIBSTDCXX" "$LIBGCCEH" "$LIBSTDCXX" \
	-Wl,-B,dynamic -static-libgcc -lsocket -lnsl -lm
printf "done.\n"

printf "Compiling zx ... "
gcc $OPTIONS -c -o zx.o zx.c
gcc $OPTFINAL -o zx.so zx.o
rm -f zx.o
printf "done.\n"

printf "Slimming and moving packages ... "
strip -x *.so
mv abci.so ../lib
mv ads.so ../lib
mv aspell.so ../lib
mv astro.so ../lib
mv com.so ../lib
mv cordic.so ../lib
mv curses.so ../lib
mv double.so ../lib
mv fastmath.so ../lib
mv fractals.so ../lib
mv gdi.so ../lib
mv gmp.so ../lib
mv gzip.so ../lib
mv iconv.so ../lib
mv ival.so ../lib
mv minizip.so ../lib
mv mpfr.so ../lib
mv net.so ../lib
mv phones.so ../lib
mv skycrane.so ../lib
mv strhash.so ../lib
mv strmap.so ../lib
mv sqlite.so ../lib
mv testlib.so ../lib
mv xls.so ../lib
mv zx.so ../lib
printf "done.\n"

echo Installed all libraries into /lib folder.
echo All done.

sync

