#!/bin/bash -e

cd "$(dirname "${BASH_SOURCE[0]}")"
. ./include/depinfo.sh

cleanbuild=0
nodeps=0
onlydeps=0
target=mpv-lib
arch=arm64
variant="${MPV_VARIANT:-standard}"

getdeps () {
	local varname="dep_${1//-/_}[*]"
	echo ${!varname}
}

wasbuilt () {
	local varname="built_${1//-/_}"
	return "${!varname:-1}"
}

markbuilt () {
	local varname="built_${1//-/_}"
	declare -g "$varname=0"
}

loadndk () {
	local ndk="$PWD/sdk/android-ndk-${v_ndk}"
	local toolchain
	toolchain=$(echo "$ndk/toolchains/llvm/prebuilt/"*)
	if [ ! -d "$toolchain" ]; then
		echo "Can't find toolchain inside NDK ($ndk)" >&2
		return 1
	fi
	export ANDROID_NDK_ROOT="$ndk"
	export PATH="$toolchain/bin:$ndk:$PWD/sdk/bin:$PATH"
}

loadarch () {
	unset CC CXX CPATH LIBRARY_PATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
	unset CFLAGS CXXFLAGS CPPFLAGS LDFLAGS
	unset PKG_CONFIG_PATH

	case "$variant" in
		standard)
			export API_LEVEL="${API_LEVEL:-28}"
			;;
		no-vulkan)
			export API_LEVEL="${API_LEVEL:-24}"
			;;
		*)
			echo "Invalid variant: $variant (expected: standard, no-vulkan)" >&2
			exit 1
			;;
	esac
	export MPV_VARIANT="$variant"

	local cc_triple
	case "$1" in
		armv7l)
			export ndk_triple=arm-linux-androideabi
			cc_triple="armv7a-linux-androideabi$API_LEVEL"
			export prefix_name=armv7l
			export android_abi=armeabi-v7a
			;;
		arm64)
			export ndk_triple=aarch64-linux-android
			cc_triple="$ndk_triple$API_LEVEL"
			export prefix_name=arm64
			export android_abi=arm64-v8a
			;;
		x86)
			export ndk_triple=i686-linux-android
			cc_triple="$ndk_triple$API_LEVEL"
			export prefix_name=x86
			export android_abi=x86
			;;
		x86_64)
			export ndk_triple=x86_64-linux-android
			cc_triple="$ndk_triple$API_LEVEL"
			export prefix_name=x86_64
			export android_abi=x86_64
			;;
		*)
			echo "Invalid architecture: $1 (supported: armv7l, arm64, x86, x86_64)" >&2
			exit 1
			;;
	esac

	export ndk_suffix="_${variant}_${prefix_name}"
	export prefix_dir="$PWD/prefix/$variant/$prefix_name"
	export CC="$cc_triple-clang"
	export CXX="$cc_triple-clang++"
	export LDFLAGS="-Wl,-O1,--icf=safe -Wl,-z,max-page-size=16384"
	export AR=llvm-ar
	export RANLIB=llvm-ranlib
	export STRIP=llvm-strip
	export NM=llvm-nm

	if ! command -v pkg-config >/dev/null; then
		echo "pkg-config is missing!" >&2
		return 1
	fi
	export PKG_CONFIG_SYSROOT_DIR="$prefix_dir"
	export PKG_CONFIG_LIBDIR="$PKG_CONFIG_SYSROOT_DIR/lib/pkgconfig"
}

setup_prefix () {
	if [ ! -d "$prefix_dir" ]; then
		mkdir -p "$prefix_dir"
		ln -s . "$prefix_dir/usr"
		ln -s . "$prefix_dir/local"
	fi

	local cpu_family=${ndk_triple%%-*}
	[[ "$cpu_family" == "i686" ]] && cpu_family=x86

	cat >"$prefix_dir/crossfile.tmp" <<CROSSFILE
[built-in options]
buildtype = 'release'
default_library = 'static'
wrap_mode = 'nodownload'
prefix = '/usr/local'
strip = true
[binaries]
c = '$CC'
cpp = '$CXX'
ar = 'llvm-ar'
nm = 'llvm-nm'
strip = 'llvm-strip'
pkgconfig = 'pkg-config'
pkg-config = 'pkg-config'
[host_machine]
system = 'android'
cpu_family = '$cpu_family'
cpu = '${CC%%-*}'
endian = 'little'
CROSSFILE
	if cmp -s "$prefix_dir"/crossfile.{tmp,txt}; then
		rm -f "$prefix_dir/crossfile.tmp"
	else
		mv "$prefix_dir"/crossfile.{tmp,txt}
	fi
}

build () {
	if [[ $1 != "mpv-lib" && ! -d deps/$1 ]]; then
		printf >&2 '\e[1;31m%s\e[m\n' "Target $1 not found (deps/$1 missing)"
		return 1
	fi
	wasbuilt "$1" && return 0
	if [ $nodeps -eq 0 ]; then
		printf >&2 '\e[1;34m%s\e[m\n' "Preparing $1 ($variant / $arch)..."
		local deps
		deps=$(getdeps "$1")
		echo >&2 "Dependencies: $deps"
		for dep in $deps; do
			build "$dep"
		done
	fi
	printf >&2 '\e[1;34m%s\e[m\n' "Building $1 ($variant / $arch)..."
	if [[ "$1" == "mpv-lib" ]]; then
		pushd ..
		BUILDSCRIPT="buildscripts/scripts/$1.sh"
	else
		pushd "deps/$1"
		BUILDSCRIPT="../../scripts/$1.sh"
	fi
	[ $cleanbuild -eq 1 ] && "$BUILDSCRIPT" clean
	"$BUILDSCRIPT" build
	popd
	# Android NDK provides libc++ (-lc++), never libstdc++ (-lstdc++)
	if [ -d "$prefix_dir/lib/pkgconfig" ]; then
		find "$prefix_dir/lib/pkgconfig" -maxdepth 1 -name '*.pc' -type f \
			-exec sed -i 's/-lstdc++/-lc++/g' {} +
	fi
	markbuilt "$1"
}

usage () {
	printf '%s\n' \
		"Usage: buildall.sh [options] [target]" \
		"Builds the specified target (default: $target)" \
		"" \
		"-n                Do not build dependencies" \
		"--only-deps       Build only dependencies of the specified target" \
		"--clean           Clean build dirs before compiling" \
		"--arch <arch>     arm64, armv7l, x86, x86_64 (default: $arch)" \
		"--variant <var>   standard (Vulkan + GLES) or no-vulkan (GLES only) (default: $variant)"
	exit 0
}

while [ $# -gt 0 ]; do
	case "$1" in
		--clean)
			cleanbuild=1
			;;
		-n|--no-deps)
			nodeps=1
			;;
		--only-deps)
			onlydeps=1
			;;
		--arch)
			shift
			arch=$1
			;;
		--variant)
			shift
			variant=$1
			;;
		-h|--help)
			usage
			;;
		-*)
			echo "Unknown flag $1" >&2
			exit 1
			;;
		*)
			target=$1
			;;
	esac
	shift
done

# Enable shaderc for standard (Vulkan) libplacebo only
if [ "$variant" == "standard" ]; then
	dep_libplacebo=(lcms2 shaderc)
else
	dep_libplacebo=(lcms2)
fi

loadndk
loadarch "$arch"
setup_prefix

if [ $onlydeps -eq 1 ]; then
	deps=$(getdeps "$target")
	for dep in $deps; do
		build "$dep"
	done
else
	build "$target"
fi

if wasbuilt "mpv-lib"; then
	ls -lh ../lib/build/outputs/aar/*.aar 2>/dev/null || :
fi

exit 0
