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
	vk_opts=(-Dvulkan=enabled -Dvk-proc-addr=enabled -Dshaderc=enabled -Dglslang=disabled)
else
	vk_opts=(-Dvulkan=disabled -Dshaderc=disabled -Dglslang=disabled)
fi

meson setup "$build" --cross-file "$prefix_dir/crossfile.txt" \
	"${vk_opts[@]}" \
	-Dlcms=enabled \
	-Dopengl=enabled \
	-Ddemos=false \
	-Dtests=false \
	-Dbench=false

ninja -C "$build" -j"$cores"
DESTDIR="$prefix_dir" ninja -C "$build" install

# Work around meson static pkg-config omission for C++ runtime
${SED:-sed} '/^Libs:/ s|$| -lc++|' "$prefix_dir/lib/pkgconfig/libplacebo.pc" -i
