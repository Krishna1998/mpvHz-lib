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

cpu=armv7-a
[[ "$ndk_triple" == "aarch64"* ]] && cpu=armv8-a
[[ "$ndk_triple" == "x86_64"* ]] && cpu=generic
[[ "$ndk_triple" == "i686"* ]] && cpu="i686 --disable-asm"

cpuflags=
[[ "$ndk_triple" == "arm"* ]] && cpuflags="$cpuflags -mfpu=neon -mcpu=cortex-a8"

args=(
	--target-os=android --enable-cross-compile
	--cross-prefix="$ndk_triple-" --cc="$CC" --pkg-config=pkg-config
	--nm=llvm-nm --strip=llvm-strip --pkg-config-flags=--static
	--arch="${ndk_triple%%-*}" --cpu=$cpu
	--extra-cflags="-I$prefix_dir/include $cpuflags"
	--extra-ldflags="-L$prefix_dir/lib $LDFLAGS"

	# Enabled libraries & HW accel (mysofa, zimg, dav1d, libxml2, mbedtls, mediacodec)
	--enable-{jni,mediacodec,mbedtls,libdav1d,libxml2,libmysofa,libzimg}
	--disable-vulkan
	--disable-static --enable-shared --enable-{gpl,version3}

	# Strip binaries for lean AARs (do NOT pass --disable-stripping)
	--enable-stripping
	--disable-{doc,programs,avdevice,devices,muxers,encoders}

	# Keep screenshot encoders & remux/dump-cache muxers
	--enable-encoder=mjpeg,png
	--enable-muxer=mov,matroska,mpegts
)

../configure "${args[@]}" || {
	[ -f ffbuild/config.log ] && tail -n 80 ffbuild/config.log
	exit 1
}
make -j"$cores"
make DESTDIR="$prefix_dir" install
