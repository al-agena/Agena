#! /bin/sh
# compile-and-install script for the plus package on Mac OS X 10.4 or later
# execute this batch file in the .../agena/src folder by typing:
# sh makeplusmacosx.sh

export OPTIONS1="-O2 -DNOINLINE -fno-common -c -force_cpusubtype_ALL -mmacosx-version-min=10.4"
export OPTIONS2="-DNOINLINE -bundle -undefined dynamic_lookup -force_cpusubtype_ALL -mmacosx-version-min=10.4"
export DDMATHFLAGS="-fno-builtin -ffloat-store -fno-unsafe-math-optimizations"

SRC_DIR="$(pwd)"
ROOT_DIR="$(cd .. && pwd)"
PORTS_DIR="$ROOT_DIR/ports"
CACHE_DIR="$ROOT_DIR/.obj_cache/macosx-$(uname -m)"
CORE_DEPS="$SRC_DIR/libagena.a $SRC_DIR/agena.h $SRC_DIR/agncfg.h"
EXPORTTO="$ROOT_DIR/lib"
export EXPORTTO

if [ "$1" = "clean" ]; then
  printf "Cleaning Mac OS X object cache and built libraries ... "
  rm -rf "$CACHE_DIR" "$PORTS_DIR/zlib-1.3.2/libz.a" "$PORTS_DIR/ival/src/fi_lib.a" "$PORTS_DIR/mapm_4.9.5/libmapm.a"
  printf "done.\n"
  exit 0
fi

mkdir -p "$CACHE_DIR" "$EXPORTTO"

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
  # Entfernt nur ein einzelnes '-c' aus den Flags für den Präprozessor (-E)
  E_FLAGS=$(printf " %s " "$CFLAGS" | sed 's/ -c / /g')
  CURRENT_HASH=$(
    (
      cd "$WORKDIR" || exit 1
      printf "%s\n" "$CFLAGS"
      gcc $E_FLAGS -E $SRCS
    ) | md5
  )
  OLD_HASH=""
  [ -f "$HASH_FILE" ] && OLD_HASH=$(cat "$HASH_FILE")
  # Unterscheidung zwischen absolutem Pfad (/...) und relativem Pfad zu WORKDIR
  case "$TARGET" in
    /*) FULL_TARGET="$TARGET" ;;
    *)  FULL_TARGET="$WORKDIR/$TARGET" ;;
  esac
  if [ ! -f "$FULL_TARGET" ] || [ "$CURRENT_HASH" != "$OLD_HASH" ]; then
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

needs_rebuild() {
  SO_FILE="$1"
  shift
  [ ! -f "$SO_FILE" ] && return 0
  for DEP in "$@" $CORE_DEPS; do
    [ -f "$DEP" ] && [ "$DEP" -nt "$SO_FILE" ] && return 0
  done
  return 1
}

# delete leftover *.o files in src/
rm -f abci.o ads.o aspell.o astro.o charbuf.o com.o cordic.o \
      curses.o dcastro.o double.o fastmath.o fractals.o gmp.o iconv.o \
      interp.o luasys.o miniz.o minizip.o moon.o mpfr.o net.o phq.o \
      phones.o skycrane.o sqlite.o sqlite3.o strhash.o strmap.o \
      sunriset.o testlib.o xls.o zx.o

printf "Compiling abci ... "
if needs_rebuild "$EXPORTTO/abci.so" abci.c; then
  gcc $OPTIONS1 -o abci.o abci.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/abci.so" abci.o || exit 1
  rm -f abci.o
fi
printf "done.\n"

printf "Compiling ADS ... "
compile_cached "$CACHE_DIR/vecoff64.o" "$OPTIONS1" "." vecoff64.c
if needs_rebuild "$EXPORTTO/ads.so" ads.c "$CACHE_DIR/vecoff64.o"; then
  gcc $OPTIONS1 -o ads.o ads.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/ads.so" ads.o "$CACHE_DIR/vecoff64.o" || exit 1
  rm -f ads.o
fi
printf "done.\n"

printf "Compiling aspell ... "
ASPELL_INC="-I/usr/local/include -I../src"
ASPELL_STATIC="-Wl,-all_load /usr/local/lib/libaspell.a -lstdc++ -lm"
if needs_rebuild "$EXPORTTO/aspell.so" aspell.c /usr/local/lib/libaspell.a; then
  gcc $OPTIONS1 $ASPELL_INC -o aspell.o aspell.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/aspell.so" aspell.o $ASPELL_STATIC || exit 1
  rm -f aspell.o
fi
printf "done.\n"

printf "Compiling astro ... "
compile_cached "$CACHE_DIR/moon.o" "$OPTIONS1" "." moon.c
compile_cached "$CACHE_DIR/sunriset.o" "$OPTIONS1" "." sunriset.c
compile_cached "$CACHE_DIR/dcastro.o" "$OPTIONS1" "." dcastro.c
if needs_rebuild "$EXPORTTO/astro.so" astro.c "$CACHE_DIR/moon.o" "$CACHE_DIR/sunriset.o" "$CACHE_DIR/dcastro.o"; then
  gcc $OPTIONS1 -o astro.o astro.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/astro.so" astro.o "$CACHE_DIR/moon.o" "$CACHE_DIR/sunriset.o" "$CACHE_DIR/dcastro.o" || exit 1
  rm -f astro.o
fi
printf "done.\n"

printf "Compiling com ... "
compile_cached "$CACHE_DIR/charbuf.o" "$OPTIONS1 -DPLUS" "." charbuf.c
compile_cached "$CACHE_DIR/luasys.o" "$OPTIONS1" "." luasys.c
compile_cached "$CACHE_DIR/com.o" "$OPTIONS1" "." com.c
if needs_rebuild "$EXPORTTO/com.so" "$CACHE_DIR/com.o" "$CACHE_DIR/luasys.o" "$CACHE_DIR/charbuf.o"; then
  gcc $OPTIONS2 -o "$EXPORTTO/com.so" "$CACHE_DIR/com.o" "$CACHE_DIR/luasys.o" "$CACHE_DIR/charbuf.o" || exit 1
fi
printf "done.\n"

printf "Compiling cordic ... "
if needs_rebuild "$EXPORTTO/cordic.so" cordic.c; then
  gcc $OPTIONS1 -o cordic.o cordic.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/cordic.so" cordic.o || exit 1
  rm -f cordic.o
fi
printf "done.\n"

printf "Compiling curses ... "
if needs_rebuild "$EXPORTTO/curses.so" curses.c; then
  gcc $OPTIONS1 -o curses.o curses.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/curses.so" curses.o -lncurses || exit 1
  rm -f curses.o
fi
printf "done.\n"

printf "Compiling double ... "
if needs_rebuild "$EXPORTTO/double.so" double.c; then
  gcc $OPTIONS1 -o double.o double.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/double.so" double.o || exit 1
  rm -f double.o
fi
printf "done.\n"

printf "Compiling fastmath ... "
if needs_rebuild "$EXPORTTO/fastmath.so" fastmath.c; then
  gcc $OPTIONS1 -Wno-strict-aliasing -o fastmath.o fastmath.c || exit 1
  gcc $OPTIONS2 -Wno-strict-aliasing -o "$EXPORTTO/fastmath.so" fastmath.o || exit 1
  rm -f fastmath.o
fi
printf "done.\n"

printf "Compiling fractals ... "
if needs_rebuild "$EXPORTTO/fractals.so" fractals.c; then
  gcc $OPTIONS1 -o fractals.o fractals.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/fractals.so" fractals.o || exit 1
  rm -f fractals.o
fi
printf "done.\n"

printf "Compiling gdi ... "
G2_DIR="$PORTS_DIR/g2agena"
GDI_INC="-I$SRC_DIR -I$G2_DIR -I$G2_DIR/src -I$G2_DIR/src/X11 -I$G2_DIR/src/PS \
  -I$G2_DIR/src/Win32 -I$G2_DIR/src/GD -I$G2_DIR/src/FIG -I/usr/local/include"
GDI_DEFS="-DLINUX=1 -DDO_PS=1 -DDO_FIG=1 -DDO_X11=1 -DDO_XDBE=1 -DDO_GD=1 -DDO_GIF=1 \
  -DSTDC_HEADERS=1 -DHAVE_SYS_TYPES_H=1 -DHAVE_SYS_STAT_H=1 -DHAVE_STDLIB_H=1 \
  -DHAVE_STRING_H=1 -DHAVE_MEMORY_H=1 -DHAVE_STRINGS_H=1 -DHAVE_INTTYPES_H=1 \
  -DHAVE_STDINT_H=1 -DHAVE_UNISTD_H=1 -DHAVE_LIMITS_H=1"
GDI_LIBS="-L/usr/X11/lib -L/usr/local/lib -lX11 -lXext -lm \
  /opt/local/lib/libz.a /opt/local/lib/libjpeg.a /opt/local/lib/libpng.a /opt/local/lib/libgd.a $G2_DIR/libg2.a"

if needs_rebuild "$EXPORTTO/gdi.so" "$SRC_DIR/gdi.c" "$G2_DIR/libg2.a" /opt/local/lib/libgd.a; then
  gcc -fno-common -fPIC -bundle -undefined dynamic_lookup -mmacosx-version-min=10.4 \
    $GDI_INC $GDI_DEFS "$SRC_DIR/gdi.c" $GDI_LIBS -o "$EXPORTTO/gdi.so" || exit 1
fi
printf "done.\n"

printf "Compiling gmp ... "
if needs_rebuild "$EXPORTTO/gmp.so" gmp.c /usr/local/lib/libgmp.a; then
  gcc $OPTIONS1 -I/usr/local/include -c gmp.c -o gmp.o || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/gmp.so" gmp.o /usr/local/lib/libgmp.a || exit 1
  rm -f gmp.o
fi
printf "done.\n"

printf "Compiling gzip ... "
ZLIB_DIR="$PORTS_DIR/zlib-1.3.2"
ZLIB_OPTS="$OPTIONS1 -DHAVE_VSNPRINTF"
ZLIB_SRCS="adler32.c crc32.c deflate.c infback.c inffast.c inflate.c inftrees.c \
trees.c zutil.c compress.c uncompr.c gzclose.c gzlib.c gzread.c gzwrite.c"
[ -f "$ZLIB_DIR/zconf.h" ] || cp "$ZLIB_DIR/zconf.h.in" "$ZLIB_DIR/zconf.h" || exit 1
compile_cached "libz.a" "$ZLIB_OPTS" "$ZLIB_DIR" $ZLIB_SRCS
if needs_rebuild "$EXPORTTO/gzip.so" "$SRC_DIR/gzip.c" "$ZLIB_DIR/libz.a"; then
  gcc $OPTIONS1 -I"$ZLIB_DIR" -o "$SRC_DIR/gzip.o" "$SRC_DIR/gzip.c" || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/gzip.so" "$SRC_DIR/gzip.o" "$ZLIB_DIR/libz.a" || exit 1
  rm -f "$SRC_DIR/gzip.o"
fi
printf "done.\n"

# build libiconv-1.19 on Mac OS X statically with the following statement in the `ports` folder:
# ./configure --prefix=/usr/local --disable-nls --enable-static --disable-shared --host=i386-apple-darwin10
printf "Compiling iconv ... "
ICONV_STATIC="../ports/libiconv-1.19/lib/.libs/libiconv.a"
ICONV_INC="-I../ports/libiconv-1.19/lib/include"
if needs_rebuild "$EXPORTTO/iconv.so" iconv.c "$ICONV_STATIC"; then
  gcc $OPTIONS1 $ICONV_INC iconv.c -o iconv.o || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/iconv.so" iconv.o $ICONV_STATIC || exit 1
  rm -f iconv.o
fi
printf "done.\n"

printf "Compiling ival ... "
IVAL_SRC_DIR="$PORTS_DIR/ival/src"
compile_cached "fi_lib.a" "$OPTIONS1" "$IVAL_SRC_DIR" "*.c"
if needs_rebuild "$EXPORTTO/ival.so" "$SRC_DIR/ival.c" "$IVAL_SRC_DIR/fi_lib.a"; then
  gcc -std=c99 -Wall -Wextra -Wfatal-errors -O2 -fPIC -DNOINLINE \
    -I"$SRC_DIR" -I"$IVAL_SRC_DIR" -L"$SRC_DIR" \
    -o "$EXPORTTO/ival.so" -bundle -undefined dynamic_lookup \
    "$SRC_DIR/ival.c" "$IVAL_SRC_DIR/fi_lib.a" -lagena -lm || exit 1
fi
printf "done.\n"

printf "Compiling mapm ... "
MAPM_DIR="$PORTS_DIR/mapm_4.9.5"
MAPM_SRCS="mapmhasn.c mapmhsin.c mapm_pow.c mapm_log.c mapm_lg2.c mapm_lg4.c \
mapm_exp.c mapm_lg3.c mapmasin.c mapmasn0.c mapm_sin.c mapm5sin.c mapmrsin.c \
mapm_cpi.c mapmsqrt.c mapmcbrt.c mapmgues.c mapmfact.c mapm_gcd.c mapmipwr.c \
mapmpwr2.c mapm_rnd.c mapm_flr.c mapm_fpf.c mapm_rcp.c mapmstck.c mapm_div.c \
mapm_mul.c mapmfmul.c mapm_fft.c mapm_add.c mapmistr.c mapm_set.c mapm_fam.c \
mapmutil.c mapmutl2.c mapmutl1.c mapmcnst.c"
compile_cached "libmapm.a" "$OPTIONS1" "$MAPM_DIR" $MAPM_SRCS
if needs_rebuild "$EXPORTTO/mapm.so" "$SRC_DIR/mapm.c" "$MAPM_DIR/libmapm.a"; then
  gcc -I"$SRC_DIR" -I"$MAPM_DIR" -Wall -O2 -DNOINLINE -std=c99 \
    -c -o "$SRC_DIR/mapm.o" "$SRC_DIR/mapm.c" || exit 1
  gcc -bundle -undefined dynamic_lookup -force_cpusubtype_ALL -mmacosx-version-min=10.4 \
    -fpic -o "$EXPORTTO/mapm.so" "$SRC_DIR/mapm.o" "$MAPM_DIR/libmapm.a" || exit 1
  rm -f "$SRC_DIR/mapm.o"
fi
printf "done.\n"

printf "Compiling minizip ... "
compile_cached "$CACHE_DIR/miniz.o" "$OPTIONS1" "." miniz.c
if needs_rebuild "$EXPORTTO/minizip.so" minizip.c "$CACHE_DIR/miniz.o"; then
  gcc $OPTIONS1 -o minizip.o minizip.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/minizip.so" minizip.o "$CACHE_DIR/miniz.o" || exit 1
  rm -f minizip.o
fi
printf "done.\n"

printf "Compiling mpfr ... "
if needs_rebuild "$EXPORTTO/mpfr.so" mpfr.c /usr/local/lib/libmpfr.a /usr/local/lib/libgmp.a; then
  gcc $OPTIONS1 -I/usr/local/include -c mpfr.c -o mpfr.o || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/mpfr.so" mpfr.o /usr/local/lib/libmpfr.a /usr/local/lib/libgmp.a || exit 1
  rm -f mpfr.o
fi
printf "done.\n"

printf "Compiling net ... "
if needs_rebuild "$EXPORTTO/net.so" net.c; then
  gcc $OPTIONS1 -o net.o net.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/net.so" net.o || exit 1
  rm -f net.o
fi
printf "done.\n"

printf "Compiling phones ... "
if needs_rebuild "$EXPORTTO/phones.so" phones.c; then
  gcc $OPTIONS1 -o phones.o phones.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/phones.so" phones.o || exit 1
  rm -f phones.o
fi
printf "done.\n"

printf "Compiling skycrane ... "
if needs_rebuild "$EXPORTTO/skycrane.so" skycrane.c; then
  gcc $OPTIONS1 -o skycrane.o skycrane.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/skycrane.so" skycrane.o || exit 1
  rm -f skycrane.o
fi
printf "done.\n"

printf "Compiling sqlite ... "
compile_cached "$CACHE_DIR/sqlite3.o" "$OPTIONS1" "." sqlite3.c
if needs_rebuild "$EXPORTTO/sqlite.so" "$SRC_DIR/sqlite.c" "$CACHE_DIR/sqlite3.o"; then
  gcc $OPTIONS1 -o "$SRC_DIR/sqlite.o" "$SRC_DIR/sqlite.c" || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/sqlite.so" "$SRC_DIR/sqlite.o" "$CACHE_DIR/sqlite3.o" || exit 1
  rm -f "$SRC_DIR/sqlite.o"
fi
printf "done.\n"

printf "Compiling strhash ... "
if needs_rebuild "$EXPORTTO/strhash.so" strhash.c; then
  gcc $OPTIONS1 -o strhash.o strhash.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/strhash.so" strhash.o || exit 1
  rm -f strhash.o
fi
printf "done.\n"

printf "Compiling strmap ... "
if needs_rebuild "$EXPORTTO/strmap.so" strmap.c; then
  gcc $OPTIONS1 -o strmap.o strmap.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/strmap.so" strmap.o || exit 1
  rm -f strmap.o
fi
printf "done.\n"

printf "Compiling testlib ... "
if needs_rebuild "$EXPORTTO/testlib.so" testlib.c; then
  gcc $OPTIONS1 -o testlib.o testlib.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/testlib.so" testlib.o || exit 1
  rm -f testlib.o
fi
printf "done.\n"

printf "Compiling xls ... "
XLS_INC="-I/usr/local/include -I/usr/local/include/xlslib -I../src"
XLS_LIBS="/usr/local/lib/libxls.a /usr/local/lib/libxlsreader.a /usr/local/lib/libxlsxio_read.a /usr/local/lib/libxlsxio_write.a /usr/local/lib/libexpat.a /usr/lib/libz.dylib /usr/lib/libiconv.dylib -lstdc++ -lm"
if needs_rebuild "$EXPORTTO/xls.so" xls.c /usr/local/lib/libxls.a /usr/local/lib/libxlsreader.a /usr/local/lib/libxlsxio_read.a /usr/local/lib/libxlsxio_write.a; then
  gcc $OPTIONS1 $XLS_INC -o xls.o xls.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/xls.so" xls.o $XLS_LIBS || exit 1
  rm -f xls.o
fi
printf "done.\n"

printf "Compiling zx ... "
if needs_rebuild "$EXPORTTO/zx.so" zx.c; then
  gcc $OPTIONS1 -o zx.o zx.c || exit 1
  gcc $OPTIONS2 -o "$EXPORTTO/zx.so" zx.o || exit 1
  rm -f zx.o
fi
printf "done.\n"

echo "Installing all libraries into /lib folder ..."
echo "All done."
