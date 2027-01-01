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

asm_args=--enable-asm
[[ "$ndk_triple" == "arm"* ]] && asm_args=

mkdir -p "$build"
cd "$build"

../configure \
	--host="$ndk_triple" --with-pic $asm_args \
	--enable-static --disable-shared \
	--enable-libunibreak --enable-fontconfig

make -j"$cores"
make DESTDIR="$prefix_dir" install
