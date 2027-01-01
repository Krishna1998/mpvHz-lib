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
	--disable-test \
	STL_LIBS="-lc++"

make -j"$cores"
make DESTDIR="$prefix_dir" install

# zimg is C++, replace -lstdc++ with -lc++ for Android NDK static linking
pc="$prefix_dir/lib/pkgconfig/zimg.pc"
if [ -f "$pc" ]; then
	${SED:-sed} -i 's/-lstdc++/-lc++/g' "$pc"
	if ! grep -q -- '-lc++' "$pc"; then
		${SED:-sed} -i '/^Libs:/ s|$| -lc++|' "$pc"
	fi
fi
