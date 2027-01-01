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

if [ "$MPV_VARIANT" != "standard" ]; then
	echo "Skipping shaderc for variant=$MPV_VARIANT"
	exit 0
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
	-DSHADERC_SKIP_TESTS=ON \
	-DSHADERC_SKIP_EXAMPLES=ON \
	-DSHADERC_SKIP_EXECUTABLES=ON \
	-DSHADERC_SKIP_COPYRIGHT_CHECK=ON \
	-DSHADERC_ENABLE_HLSL=OFF \
	-DSHADERC_ENABLE_WERROR_COMPILE=OFF \
	-DSPIRV_SKIP_EXECUTABLES=ON \
	-DSPIRV_SKIP_TESTS=ON \
	-DENABLE_GLSLANG_BINARIES=OFF \
	-DENABLE_OPT=ON

ninja -j"$cores" shaderc_combined
mkdir -p "$prefix_dir/include/shaderc" "$prefix_dir/lib/pkgconfig"
cp ../libshaderc/include/shaderc/*.h "$prefix_dir/include/shaderc/"
cp libshaderc/libshaderc_combined.a "$prefix_dir/lib/libshaderc_combined.a"

cat >"$prefix_dir/lib/pkgconfig/shaderc.pc" <<EOF
prefix=/usr/local
exec_prefix=\${prefix}
libdir=\${exec_prefix}/lib
includedir=\${prefix}/include

Name: shaderc
Description: Tools and libraries for Vulkan shader compilation
Version: 2026.5
Libs: -L\${libdir} -lshaderc_combined -lc++ -lm
Cflags: -I\${includedir}
EOF
