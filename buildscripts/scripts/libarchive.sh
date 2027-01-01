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

cmake .. -G Ninja \
	-DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_ROOT/build/cmake/android.toolchain.cmake" \
	-DANDROID_ABI="$android_abi" \
	-DANDROID_PLATFORM="android-$API_LEVEL" \
	-DCMAKE_INSTALL_PREFIX=/usr/local \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-DBUILD_SHARED_LIBS=OFF \
	-DENABLE_INSTALL=ON \
	-DENABLE_TEST=OFF \
	-DENABLE_TAR=OFF \
	-DENABLE_CPIO=OFF \
	-DENABLE_CAT=OFF \
	-DENABLE_UNZIP=OFF \
	-DENABLE_OPENSSL=OFF \
	-DENABLE_MBEDTLS=OFF \
	-DENABLE_NETTLE=OFF \
	-DENABLE_ICONV=OFF \
	-DENABLE_LIBXML2=OFF \
	-DENABLE_EXPAT=OFF \
	-DENABLE_ACL=OFF \
	-DENABLE_XATTR=OFF \
	-DENABLE_LZ4=OFF \
	-DENABLE_ZSTD=OFF \
	-DENABLE_LZMA=OFF \
	-DENABLE_BZip2=OFF \
	-DENABLE_LIBB2=OFF \
	-DENABLE_CNG=OFF \
	-DENABLE_PCREPOSIX=OFF \
	-DENABLE_PCRE2POSIX=OFF \
	-DENABLE_ZLIB=ON

ninja -j"$cores"
DESTDIR="$prefix_dir" ninja install
