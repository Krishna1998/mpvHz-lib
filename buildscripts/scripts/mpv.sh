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

# 2x playback-speed stutter backport (upstream mpv PR #18997 + PR #18998):
# buffered-audio speed history, then software AO queue trim.
# queue-trim stacks on audio-history, so apply both together when not present.
if ! git apply --reverse --check ../../patches/mpv-speed-queue-trim.patch 2>/dev/null; then
	if ! git apply --reverse --check ../../patches/mpv-speed-audio-history.patch 2>/dev/null; then
		git apply ../../patches/mpv-speed-audio-history.patch
	fi
	git apply ../../patches/mpv-speed-queue-trim.patch
fi

iconv_opt=enabled
extra_meson_args=()
if [ "$API_LEVEL" -lt 28 ]; then
	# Bionic libc added iconv in API 28; build static GNU libiconv BEFORE unsetting CC/CXX
	if [ ! -f "$prefix_dir/lib/libiconv.a" ] || [ ! -f "$prefix_dir/include/iconv.h" ]; then
		if [ ! -d ../libiconv ]; then
			echo >&2 "Error: buildscripts/deps/libiconv missing (required for API < 28)"
			exit 1
		fi
		(cd ../libiconv && ../../scripts/libiconv.sh build)
	fi
	extra_meson_args+=(
		"-Dc_args=['-I$prefix_dir/include']"
		"-Dc_link_args=['-L$prefix_dir/lib', '-Wl,-O1,--icf=safe', '-Wl,-z,max-page-size=16384']"
	)
fi

unset CC CXX

# Guard against cached mujs.pc files missing a version string
if [ -f "$prefix_dir/lib/pkgconfig/mujs.pc" ]; then
	. ../../include/depinfo.sh
	${SED:-sed} -i "s/^Version: \.0$/Version: ${v_mujs:-1.3.7}/" "$prefix_dir/lib/pkgconfig/mujs.pc"
fi

if [ "$MPV_VARIANT" == "standard" ]; then
	vk_opt=enabled
	# Android NDK ships libvulkan.so without vulkan.pc; provide one using Vulkan-Headers
	vk_hdr_src="../libplacebo/3rdparty/Vulkan-Headers/include"
	if [ -d "$vk_hdr_src/vulkan" ]; then
		mkdir -p "$prefix_dir/include"
		cp -rf "$vk_hdr_src/vulkan" "$prefix_dir/include/"
		[ -d "$vk_hdr_src/vk_video" ] && cp -rf "$vk_hdr_src/vk_video" "$prefix_dir/include/"
		vk_patch=$(grep -E '^#define VK_HEADER_VERSION ' "$prefix_dir/include/vulkan/vulkan_core.h" | awk '{print $3}' | head -n 1)
	fi
	vk_patch="${vk_patch:-309}"
	mkdir -p "$prefix_dir/lib/pkgconfig"
	cat >"$prefix_dir/lib/pkgconfig/vulkan.pc" <<EOF
prefix=/usr/local
includedir=\${prefix}/include

Name: vulkan
Description: Vulkan Loader (Android NDK)
Version: 1.4.${vk_patch}
Libs: -lvulkan
Cflags: -I\${includedir}
EOF
else
	vk_opt=disabled
fi

meson setup "$build" --cross-file "$prefix_dir/crossfile.txt" \
	--default-library shared \
	"${extra_meson_args[@]}" \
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
