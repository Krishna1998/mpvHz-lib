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

[ -f configure ] || ./autogen.sh

mkdir -p "$build"
cd "$build"

../configure \
	--host="$ndk_triple" --with-pic \
	--enable-static --disable-shared \
	--disable-test

make -j"$cores"
make DESTDIR="$prefix_dir" install

# zimg is C++, ensure -lc++ is present for static consumers (FFmpeg/mpv)
pc="$prefix_dir/lib/pkgconfig/zimg.pc"
if [ -f "$pc" ] && ! grep -q -- '-lc++' "$pc"; then
	${SED:-sed} -i '/^Libs:/ s|$| -lc++|' "$pc"
fi
