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
meson setup "$build" --cross-file "$prefix_dir/crossfile.txt" \
	-Dfft=builtin -Dresampler=builtin \
	-Dladspa=disabled -Dlv2=disabled -Dvamp=disabled \
	-Dcmdline=disabled -Dtests=disabled -Djni=disabled

ninja -C "$build" -j"$cores"
DESTDIR="$prefix_dir" ninja -C "$build" install

pc="$prefix_dir/lib/pkgconfig/rubberband.pc"
if [ -f "$pc" ]; then
	if ! grep -qE '^Libs:.*-lc\+\+([[:space:]]|$)' "$pc"; then
		${SED:-sed} -i '/^Libs:/ s|$| -lc++|' "$pc"
	fi
	if ! grep -qE '^Libs:.*-lm([[:space:]]|$)' "$pc"; then
		${SED:-sed} -i '/^Libs:/ s|$| -lm|' "$pc"
	fi
fi
