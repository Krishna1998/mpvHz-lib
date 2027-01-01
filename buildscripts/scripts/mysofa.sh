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
	-DBUILD_STATIC_LIBS=ON \
	-DBUILD_TESTS=OFF \
	-DCODE_COVERAGE=OFF \
	-DMATH="-lm"

ninja -j"$cores"
DESTDIR="$prefix_dir" ninja install

# Ensure static lib deps are declared for FFmpeg pkg-config lookup
pc="$prefix_dir/lib/pkgconfig/libmysofa.pc"
if [ -f "$pc" ] && ! grep -q -- '-lz' "$pc"; then
	${SED:-sed} -i '/^Libs.private:/ s|$| -lz -lm|' "$pc" || true
fi
