#!/bin/bash -e

. ../../include/path.sh

if [ "$1" == "build" ]; then
	true
elif [ "$1" == "clean" ]; then
	make clean
	exit 0
else
	exit 255
fi

make clean || true

# LuaJIT requires a host compiler matching target pointer width (32-bit vs 64-bit)
case "$prefix_name" in
	arm64|x86_64)
		host_cc="gcc"
		;;
	armv7l|x86)
		host_cc="gcc -m32"
		;;
	*)
		echo "Unsupported arch for LuaJIT: $prefix_name" >&2
		exit 1
		;;
esac

make -j"$cores" amalg \
	HOST_CC="$host_cc" \
	CROSS="$ndk_triple-" \
	TARGET_SYS=Linux \
	STATIC_CC="$CC" \
	DYNAMIC_CC="$CC -fPIC" \
	TARGET_LD="$CC" \
	TARGET_AR="$AR rcus" \
	TARGET_STRIP="$STRIP" \
	TARGET_FLAGS="-fPIC -D__ANDROID_API__=$API_LEVEL" \
	BUILDMODE=static \
	PREFIX=/usr/local

make install \
	BUILDMODE=static \
	PREFIX=/usr/local \
	DESTDIR="$prefix_dir"

# Ensure no stale shared library confuses static linking
rm -f "$prefix_dir"/lib/libluajit-*.so*
