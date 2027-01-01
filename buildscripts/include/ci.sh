#!/bin/bash -e

cd "$(dirname "${BASH_SOURCE[0]}")/.."
. ./include/depinfo.sh

msg () {
	printf '==> %s\n' "$1"
}

export IN_CI=1
export WGET="wget --tries=3 --retry-connrefused -q"

VARIANT="${MPV_VARIANT:-standard}"
ARCH="${MPV_ARCH:-arm64}"

case "$1" in
	export)
		echo "CACHE_IDENTIFIER=${ci_tarball_prefix}-${VARIANT}-${ARCH}"
		echo "MPV_VARIANT=${VARIANT}"
		echo "MPV_ARCH=${ARCH}"
		exit 0
		;;
	install-sdk)
		msg "Fetching Android SDK & NDK ($v_ndk)"
		./include/download-sdk.sh
		exit 0
		;;
	install-deps)
		msg "Fetching source dependencies ($VARIANT)"
		dl_args=()
		[ "$VARIANT" == "no-vulkan" ] && dl_args+=(--skip-shaderc)
		[ "$VARIANT" == "standard" ] && dl_args+=(--skip-libiconv)
		./include/download-deps.sh "${dl_args[@]}"
		exit 0
		;;
	build-prefix)
		msg "Building native dependencies for $VARIANT / $ARCH"
		mkdir -p "$CACHE_FOLDER"
		cache_file="$CACHE_FOLDER/${ci_tarball_prefix}-${VARIANT}-${ARCH}.tgz"
		if [ -f "$cache_file" ]; then
			msg "Restoring cached prefix: $cache_file"
			tar -xzf "$cache_file"
		else
			./buildall.sh --variant "$VARIANT" --arch "$ARCH" --only-deps mpv
			msg "Saving prefix cache: $cache_file"
			tar -czf "$cache_file" "prefix/$VARIANT/$ARCH"
		fi
		exit 0
		;;
	build-mpv)
		msg "Building libmpv ($VARIANT / $ARCH)"
		./buildall.sh -n --variant "$VARIANT" --arch "$ARCH" mpv || {
			build_dir="deps/mpv/_build_${VARIANT}_${ARCH}"
			[ -f "$build_dir/meson-logs/meson-log.txt" ] && cat "$build_dir/meson-logs/meson-log.txt"
			exit 1
		}
		exit 0
		;;
	package-aar)
		msg "Packaging stripped AAR for $VARIANT"
		./buildall.sh -n --variant "$VARIANT" --arch arm64 mpv-lib
		exit 0
		;;
	*)
		echo "Usage: ci.sh {export|install-sdk|install-deps|build-prefix|build-mpv|package-aar}" >&2
		exit 1
		;;
esac
