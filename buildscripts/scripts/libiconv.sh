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

# Guard: never silently fall back to host gcc when cross-compiling
if [ -z "$CC" ]; then
	echo >&2 "Error: CC is unset in libiconv.sh (expected Android NDK cross-compiler)"
	exit 1
fi

# Build only libiconv (static) + iconv.h; skip srclib/src/po/man/tests
../configure \
	--host="$ndk_triple" \
	--prefix=/usr/local \
	--enable-static \
	--disable-shared \
	--disable-nls \
	--disable-rpath \
	CC="$CC" \
	AR="${AR:-llvm-ar}" \
	RANLIB="${RANLIB:-llvm-ranlib}" \
	NM="${NM:-llvm-nm}" \
	STRIP="${STRIP:-llvm-strip}" \
	CFLAGS="-O2 -fPIC -D__ANDROID_API__=$API_LEVEL"

make lib/localcharset.h
make -j"$cores" -C lib
make -C lib DESTDIR="$prefix_dir" install
mkdir -p "$prefix_dir/include"
install -m 644 include/iconv.h.inst "$prefix_dir/include/iconv.h"

# Verify libiconv.a was compiled for the target Android architecture, not host x86_64
if command -v readelf >/dev/null 2>&1; then
	machine=$(readelf -h "$prefix_dir/lib/libiconv.a" 2>/dev/null | awk -F: '/Machine:/{print $2; exit}')
	echo "libiconv.a target machine:$machine"
	case "$ndk_triple" in
		aarch64*) echo "$machine" | grep -qi 'AArch64' ;;
		arm*)     echo "$machine" | grep -qi 'ARM' ;;
		i686*)    echo "$machine" | grep -qi '80386' ;;
		x86_64*)  echo "$machine" | grep -qi 'X86-64' ;;
	esac || {
		echo >&2 "Error: libiconv.a machine mismatch ($machine) for $ndk_triple"
		exit 1
	}
fi
