# RPM building file for Fedora 45
# ! build Agena in /root/agena !
Name: agena
Version: 7.13.7
Release: 1
# change Release number in build.sh file, as well.
AutoReqProv: no
License: GPL v2
Group: Development/Languages
Source: http://downloads.sourceforge.net/agena/%{name}-%{version}-src.tar.gz
Summary: Agena is a procedural programming language.
#BuildRequires: ncurses, readline, freetype, fontconfig, libpng, zlib, expat, jpeg, gd, iconv, intl, xpm, libiconv, xpm, libintl, libgd
BuildRoot: %{_tmppath}/%{name}-%{version}
URL: http://agena.sourceforge.net
Packager: Alexander Walz
Vendor: Alexander Walz
Provides: agena libagena.so()(64bit)
%description
Agena is an easy-to-learn procedural programming language designed for science,
scripting, and many other applications.

Its syntax resembles very simplified Algol 68 with elements taken from Lua
and SQL.

Agena provides fast real and complex arithmetics, efficient text processing,
flexible data structures, intelligent procedures and package management.
%prep
# unpack the source and cd into the SOURCE directory
%build
%install
# for sanity protection, make sure the Buildroot is empty
rm -rf $RPM_BUILD_ROOT
mkdir -p $RPM_BUILD_ROOT/usr/agena
mkdir -p $RPM_BUILD_ROOT/usr/agena/lib
mkdir -p $RPM_BUILD_ROOT/usr/agena/data
mkdir -p $RPM_BUILD_ROOT/usr/agena/data/aspell
mkdir -p $RPM_BUILD_ROOT/usr/agena/doc
mkdir -p $RPM_BUILD_ROOT/usr/agena/share
mkdir -p $RPM_BUILD_ROOT/usr/agena/share/fractint
mkdir -p $RPM_BUILD_ROOT/usr/agena/share/icons
mkdir -p $RPM_BUILD_ROOT/usr/agena/share/schemes
mkdir -p $RPM_BUILD_ROOT/usr/agena/share/scripting
mkdir -p $RPM_BUILD_ROOT/usr/local
mkdir -p $RPM_BUILD_ROOT/usr/local/bin
mkdir -p $RPM_BUILD_ROOT/usr/local/lib
mkdir -p $RPM_BUILD_ROOT/usr/lib
mkdir -p $RPM_BUILD_ROOT/usr/lib64/pkgconfig
# Documentation etc.
cp /root/agena/doc/agena-crashcourse.pdf $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/doc/agena-primer.pdf $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/doc/agena-quickref.xls $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/doc/agena-reference.pdf $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/doc/ascii.xls $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/doc/regex.txt $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/doc/SQLite.agn $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/doc/SQLite.htm $RPM_BUILD_ROOT/usr/agena/doc
cp /root/agena/installers/rpmsuse/agena.pc $RPM_BUILD_ROOT/usr/lib64/pkgconfig
# Data files
cp /root/agena/data/airlines.csv $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/airlines.txt $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/cities.dbf $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/cities.kdx $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/cities.txt $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/country.csv $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/fullres.npy $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/fullres.txt $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/gothic.csv $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/hotel.sav $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/hotel.sav $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/langreg.csv $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/sunspots.csv $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/sunspots.txt $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/timezone.csv $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/viking2.csv $RPM_BUILD_ROOT/usr/agena/data
cp /root/agena/data/viking2.txt $RPM_BUILD_ROOT/usr/agena/data
cp -r /root/agena/data/aspell/. $RPM_BUILD_ROOT/usr/agena/data/aspell
# Libraries
cp /root/agena/lib/abci.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/abci.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/ads.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/ads.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/agenaini.spl $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/ansi.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/aspell.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/aspell.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/astro.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/astro.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/com.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/cordic.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/curses.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/curses.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/divs.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/double.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/double.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/fastmath.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/fractals.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/fractals.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/gdi.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/gdi.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/gzip.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/iconv.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/iconv.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/ival.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/ival.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/kiss.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/library.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/mapm.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/mapm.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/minizip.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/gmp.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/gmp.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/maple.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/mpfr.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/mpfr.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/net.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/net.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/numpy.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/phones.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/phones.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/skycrane.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/skycrane.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/strhash.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/strmap.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/sqlite.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/tar.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/telex.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/testlib.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/unimath.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/xls.agn $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/xls.so $RPM_BUILD_ROOT/usr/agena/lib
cp /root/agena/lib/zx.so $RPM_BUILD_ROOT/usr/agena/lib
# Schema files
cp /root/agena/share/schemes/agena.dat $RPM_BUILD_ROOT/usr/agena/share/schemes
cp /root/agena/share/schemes/agena.lang $RPM_BUILD_ROOT/usr/agena/share/schemes
cp /root/agena/share/schemes/agena.sch $RPM_BUILD_ROOT/usr/agena/share/schemes
cp /root/agena/share/schemes/agena.xml $RPM_BUILD_ROOT/usr/agena/share/schemes
cp /root/agena/share/schemes/nedit.rc $RPM_BUILD_ROOT/usr/agena/share/schemes
cp /root/agena/share/schemes/readme.txt $RPM_BUILD_ROOT/usr/agena/share/schemes
cp /root/agena/share/icons/aedit256.gif $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/aedit256.ico $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena.ico $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena.png $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena128x128.ico $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena128x128.png $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena256.ico $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena64x64.ico $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena64x64.png $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena64x64.ppf $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena8b.gif $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agena8b.ico $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agenasmall.ico $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/icons/agenasmall.png $RPM_BUILD_ROOT/usr/agena/share/icons
cp /root/agena/share/scripting/cpuinfo.agn $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/cpuinfo.bat $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/drive.agn $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/drive.bat $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/getopt.agn $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/ln.agn $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/memory.agn $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/memory.bat $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/whereis.agn $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/whereis.bat $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/scripting/whereis.cmd $RPM_BUILD_ROOT/usr/agena/share/scripting
cp /root/agena/share/fractint/alamo.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/alamo.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/bagheram.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/bagheram.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/bordeaux.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/bordeaux.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/bordsprg.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/bordsprg.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/brgtsaph.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/brgtsaph.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/chloro.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/chloro.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/chloro2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/chloro2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/cinemat.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/cinemat.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/courtyrd.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/courtyrd.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/cyannavy.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/cyannavy.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/cynvbord.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/cynvbord.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/dancooper.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/dancooper.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/donald.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/donald.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/drowning.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/drowning.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/fa18raaf.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/fa18raaf.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/fa18usaf.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/fa18usaf.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o3.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o3.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o4.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o4.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o5.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o5.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o6.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/h2o6.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez3.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez3.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez4.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez4.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez5.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez5.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez6.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/hafez6.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/iaf.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/iaf.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/khancita.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/khancita.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/lime.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/lime.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/m-maybe.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/m-maybe.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/maga.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/maga.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/mondrian.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/mondrian.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/oasis.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/oasis.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/office.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/office.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/office2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/office2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/orgteal.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/orgteal.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/orozil.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/orozil.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/orozil2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/orozil2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/painter.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/painter.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/paintr2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/paintr2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/pinkmos2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/pinkmos2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/pinkmosq.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/pinkmosq.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/pluto.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/pluto.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism3.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism3.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism4.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism4.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism5.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/prism5.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand01.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand01.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand02.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand02.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand03.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand03.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand04.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rand04.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rauschen.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/rauschen.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/realcsi1.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/realcsi1.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/realcsi2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/realcsi2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/realcsi3.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/realcsi3.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/sapphire.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/sapphire.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/shirhotl.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/shirhotl.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectra2.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectra2.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectra3.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectra3.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectra4.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectra4.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectral.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/spectral.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/teahouse.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/teahouse.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/usa.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/usa.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/velvet.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/velvet.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/y2ktechn.gif $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/y2ktechn.map $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/share/fractint/alexmaps.txt $RPM_BUILD_ROOT/usr/agena/share/fractint
cp /root/agena/src/agena $RPM_BUILD_ROOT/usr/local/bin
cp /root/fltk-1.4.5/editor/agenaedit $RPM_BUILD_ROOT/usr/local/bin
cp /root/agena/change.log $RPM_BUILD_ROOT/usr/agena
cp /root/agena/src/libagena.a $RPM_BUILD_ROOT/usr/local/lib
cp /root/agena/src/libagena.so $RPM_BUILD_ROOT/usr/local/lib
cp /root/agena/licence $RPM_BUILD_ROOT/usr/agena
# Srglue/Sragena
#cp /root/agena/ports/sragena-105/src/srglue $RPM_BUILD_ROOT/usr/local/bin
#cp /root/agena/ports/sragena-105/src/sragena $RPM_BUILD_ROOT/usr/local/bin
#cp /root/agena/ports/sragena-105/README.srglue $RPM_BUILD_ROOT/usr/agena
mkdir -p $RPM_BUILD_ROOT/usr/bin $RPM_BUILD_ROOT/usr/lib64/pkgconfig $RPM_BUILD_ROOT/usr/local/include
ln -sf ../local/bin/agena $RPM_BUILD_ROOT/usr/bin/agena
ln -sf ../local/bin/agenaedit $RPM_BUILD_ROOT/usr/bin/agenaedit
ln -sf ../local/lib/libagena.so $RPM_BUILD_ROOT/usr/lib64/libagena.so
cp /root/agena/src/agena.h /root/agena/src/agn*.h /root/agena/src/agenalib.h /root/agena/src/lstate.h $RPM_BUILD_ROOT/usr/local/include
find $RPM_BUILD_ROOT/usr/agena -type d -exec chmod 755 {} +
find $RPM_BUILD_ROOT/usr/agena -type f -exec chmod 644 {} +
chmod 755 $RPM_BUILD_ROOT/usr/agena/lib/*.so
chmod 755 $RPM_BUILD_ROOT/usr/local/bin/agena
chmod 755 $RPM_BUILD_ROOT/usr/local/bin/agenaedit
chmod 644 $RPM_BUILD_ROOT/usr/local/lib/libagena.a
chmod 755 $RPM_BUILD_ROOT/usr/local/lib/libagena.so
chmod 644 $RPM_BUILD_ROOT/usr/lib64/pkgconfig/agena.pc
%files
%defattr(-,root,root)
/usr/agena/doc
/usr/agena/share
# no need to specify share subdirs
# do not remove agena.ini file, so do not delete /usr/agena/lib subdirectory completely
/usr/agena/change.log
/usr/agena/licence
#/usr/agena/README.srglue
/usr/agena/data/airlines.csv
/usr/agena/data/airlines.txt
/usr/agena/data/aspell
/usr/agena/data/cities.dbf
/usr/agena/data/cities.kdx
/usr/agena/data/cities.txt
/usr/agena/data/country.csv
/usr/agena/data/fullres.npy
/usr/agena/data/fullres.txt
/usr/agena/data/gothic.csv
/usr/agena/data/hotel.sav
/usr/agena/data/langreg.csv
/usr/agena/data/sunspots.csv
/usr/agena/data/sunspots.txt
/usr/agena/data/timezone.csv
/usr/agena/data/viking2.csv
/usr/agena/data/viking2.txt
# Libraries
/usr/agena/lib/abci.agn
/usr/agena/lib/abci.so
/usr/agena/lib/ads.agn
/usr/agena/lib/ads.so
/usr/agena/lib/agenaini.spl
/usr/agena/lib/ansi.agn
/usr/agena/lib/aspell.agn
/usr/agena/lib/aspell.so
/usr/agena/lib/astro.agn
/usr/agena/lib/astro.so
/usr/agena/lib/com.so
/usr/agena/lib/cordic.so
/usr/agena/lib/curses.agn
/usr/agena/lib/curses.so
/usr/agena/lib/divs.agn
/usr/agena/lib/double.agn
/usr/agena/lib/double.so
/usr/agena/lib/fastmath.so
/usr/agena/lib/fractals.agn
/usr/agena/lib/fractals.so
/usr/agena/lib/gdi.agn
/usr/agena/lib/gdi.so
/usr/agena/lib/gmp.agn
/usr/agena/lib/gmp.so
/usr/agena/lib/gzip.so
/usr/agena/lib/iconv.agn
/usr/agena/lib/iconv.so
/usr/agena/lib/ival.agn
/usr/agena/lib/ival.so
/usr/agena/lib/kiss.agn
/usr/agena/lib/library.agn
/usr/agena/lib/maple.agn
/usr/agena/lib/mapm.agn
/usr/agena/lib/mapm.so
/usr/agena/lib/minizip.so
/usr/agena/lib/mpfr.agn
/usr/agena/lib/mpfr.so
/usr/agena/lib/net.agn
/usr/agena/lib/net.so
/usr/agena/lib/numpy.agn
/usr/agena/lib/phones.agn
/usr/agena/lib/phones.so
/usr/agena/lib/skycrane.agn
/usr/agena/lib/skycrane.so
/usr/agena/lib/sqlite.so
/usr/agena/lib/strhash.so
/usr/agena/lib/strmap.so
/usr/agena/lib/tar.agn
/usr/agena/lib/telex.agn
/usr/agena/lib/testlib.so
/usr/agena/lib/unimath.agn
/usr/agena/lib/xls.agn
/usr/agena/lib/xls.so
/usr/agena/lib/zx.so
/usr/local/lib/libagena.a
/usr/local/lib/libagena.so
/usr/lib64/pkgconfig/agena.pc
/usr/bin/agena
/usr/bin/agenaedit
/usr/local/bin/agena
/usr/local/bin/agenaedit
/usr/lib64/libagena.so
/usr/local/include/*
#/usr/local/bin/srglue
#/usr/local/bin/sragena
#%doc /usr/local/info/agena.info
#%doc %attr(0444,root,root) /usr/local/man/man1/indent.1
#%doc COPYING AUTHORS README NEWS
%post
/sbin/ldconfig
echo ""
echo "The Agena binary has been put in the /usr/local/bin folder."
echo ""
echo "The Agena library files libagena.* have been put in the /usr/local/lib folder."
echo ""
echo "All other Agena files including the manual may be found in /usr/agena."
echo ""
echo "The main Agena library folder is /usr/agena/lib."
echo ""
%changelog
* Tue Dec 08 2026 Alexander Walz <noemailplease@users.sourceforge.net> - 7.13.6-1
- Fedora 45 x86_64 release
