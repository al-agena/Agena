#!/bin/sh
# Shell script for building a 64-bit Agena RPM package on Fedora / modern RPM distros
# Execute this script in the /root/agena/installers/rpmsuse folder
set -e

export AGENANAME="agena-7.13.7"
export AGENADIR="/root/agena"
export REL="-1"

rpmdev-setuptree

strip --strip-unneeded /root/agena/src/libagena.a
strip /root/fltk-1.4.5/editor/agenaedit
rpmbuild -bb ./agena.spec

cp -f /root/rpmbuild/RPMS/x86_64/$AGENANAME$REL.x86_64.rpm $AGENADIR/$AGENANAME-linux.x86_64.rpm

echo "Fertig: $AGENADIR/$AGENANAME-linux.x86_64.rpm"
