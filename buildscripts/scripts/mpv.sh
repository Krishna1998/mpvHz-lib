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

unset CC CXX

if [ "$MPV_VARIANT" == "standard" ]; then
	vk_opt=enabled
else
	vk_opt=disabled
fi

iconv_opt=disabled
[ "$API_LEVEL" -ge 28 ] && iconv_opt=enabled

meson setup "$build" --cross-file "$prefix_dir/crossfile.txt" \
	--default-library shared \
	-Dlibmpv=true -Dcplayer=false -Dmanpage-build=disabled \
	-Diconv="$iconv_opt" \
	-Dlua=luajit \
	-Djavascript=enabled \
	-Dlibcurl=enabled \
	-Dlibarchive=enabled \
	-Duchardet=enabled \
	-Drubberband=enabled \
	-Dlcms2=enabled \
	-Dzimg=enabled \
	-Daaudio=enabled -Dopensles=enabled -Daudiotrack=enabled \
	-Dgl=enabled -Degl-android=enabled -Dandroid-media-ndk=enabled \
	-Dvulkan="$vk_opt" \
	-Dlibbluray=disabled \
	-Ddvdnav=disabled \
	-Ddvda=disabled \
	-Ddvbin=disabled \
	-Dcplugins=disabled \
	-Dlibavdevice=disabled

ninja -C "$build" -j"$cores"
if [ -f "$build/libmpv.a" ]; then
	echo >&2 "Unexpected static libmpv.a produced; forcing clean rebuild."
	"$0" clean
	exec "$0" build
fi
DESTDIR="$prefix_dir" ninja -C "$build" install
