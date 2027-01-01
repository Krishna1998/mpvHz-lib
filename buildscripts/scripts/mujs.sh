#!/bin/bash -e

. ../../include/path.sh

if [ "$1" == "build" ]; then
	true
elif [ "$1" == "clean" ]; then
	rm -rf build
	exit 0
else
	exit 255
fi

rm -rf build

make -j"$cores" \
	CC="$CC" \
	AR="$AR" \
	RANLIB="$RANLIB" \
	HAVE_READLINE=no \
	OPTIM="-O2 -fPIC -D__ANDROID_API__=$API_LEVEL" \
	build/release/libmujs.a

mkdir -p "$prefix_dir/include" "$prefix_dir/lib/pkgconfig"
cp mujs.h "$prefix_dir/include/mujs.h"
cp build/release/libmujs.a "$prefix_dir/lib/libmujs.a"

ver=$(grep -oE 'MUJS_VERSION_MAJOR [0-9]+' mujs.h | awk '{print $2}' || echo "1")
cat >"$prefix_dir/lib/pkgconfig/mujs.pc" <<EOF
prefix=/usr/local
exec_prefix=\${prefix}
libdir=\${exec_prefix}/lib
includedir=\${prefix}/include

Name: mujs
Description: Lightweight embeddable JavaScript interpreter
Version: ${ver}.0
Libs: -L\${libdir} -lmujs -lm
Cflags: -I\${includedir}
EOF
