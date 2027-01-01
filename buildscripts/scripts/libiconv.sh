#!/bin/bash -e

. ../../include/path.sh

build="_build$ndk_suffix"

if [ "$1" == "build" ]; then
	true
elif [ "$1" == "clean" ]; then
	rm -rf "$build"
	exit 0
else
	exit 255
fi

mkdir -p "$build"
cd "$build"

# Build only libiconv (static) + iconv.h; skip srclib/src/po/man/tests
../configure \
	--host="$ndk_triple" \
	--prefix=/usr/local \
	--enable-static \
	--disable-shared \
	--disable-nls \
	--disable-rpath \
	CFLAGS="-O2 -fPIC"

make lib/localcharset.h
make -j"$cores" -C lib
make -C lib DESTDIR="$prefix_dir" install
mkdir -p "$prefix_dir/include"
install -m 644 include/iconv.h.inst "$prefix_dir/include/iconv.h"
