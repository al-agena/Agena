#!/bin/sh
# This script builds and installs Agena and the plus packages on Fedora / openSUSE / Linux
# Execute this script in the Agena src folder

set -e

make clean
rm -f *.o *.so *.a
make config
make opensuse -j$(nproc)
sh makeplusopensuse.sh

mkdir -p /usr/local/lib /usr/local/include
cp -f agena /usr/bin/
cp -f libagena.so libagena.a /usr/local/lib/


if [ -d /usr/lib64 ]; then
  ln -sf /usr/local/lib/libagena.so /usr/lib64/libagena.so
else
  ln -sf /usr/local/lib/libagena.so /usr/lib/libagena.so
fi

cp -f agena.h agnxlib.h agncmpt.h agnconf.h agnhlps.h agenalib.h lstate.h /usr/local/include/
chmod 755 /usr/bin/agena
chmod 644 /usr/local/lib/libagena.so /usr/local/lib/libagena.a
chmod 644 /usr/local/include/agena.h /usr/local/include/agn*.h /usr/local/include/agenalib.h
ldconfig

