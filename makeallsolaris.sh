#!/usr/bin/sh

# ====================================================================
# PERMANENT SYSTEM OVERRIDES (Forces correct binaries via PATH)
# ====================================================================

LDFLAGS="-Wl,-m,elf_i386_solaris"
export LDFLAGS

cd src
# Run using the dot (.) command so the sub-script inherits our PATH wrappers perfectly
. ./makesolaris.sh
cp libagena.* /usr/local/lib
cd ..

cd ../fltk-1.3.8/editor
make clean
make
strip agenaedit
cd ../../agena

