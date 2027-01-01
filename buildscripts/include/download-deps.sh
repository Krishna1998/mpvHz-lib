#!/bin/bash -e

. ./include/depinfo.sh

[ -z "$IN_CI" ] && IN_CI=0
[ -z "$WGET" ] && WGET="wget -q --show-progress"
SKIP_SHADERC="${SKIP_SHADERC:-0}"
SKIP_LIBICONV="${SKIP_LIBICONV:-0}"

for arg in "$@"; do
	case "$arg" in
		--skip-shaderc) SKIP_SHADERC=1 ;;
		--skip-libiconv) SKIP_LIBICONV=1 ;;
	esac
done

mkdir -p deps && cd deps

clone_or_keep () {
	local dir=$1 url=$2 ref=$3
	if [ ! -d "$dir" ]; then
		local args=()
		[ "$IN_CI" -eq 1 ] && args+=(--depth=1)
		[ -n "$ref" ] && args+=(-b "$ref")
		git clone "${args[@]}" "$url" "$dir"
	fi
}

clone_pinned_sha () {
	local dir=$1 url=$2 sha=$3 submodules=${4:-0}
	if [ ! -d "$dir" ]; then
		if [ "$IN_CI" -eq 1 ] && [ -n "$sha" ]; then
			mkdir -p "$dir"
			(
				cd "$dir"
				git init -q
				git remote add origin "$url"
				git fetch --depth=1 origin "$sha"
				git checkout -q FETCH_HEAD
				if [ "$submodules" -eq 1 ]; then
					git submodule update --init --recursive --depth=1
				fi
			)
		else
			local args=()
			[ "$submodules" -eq 1 ] && args+=(--recursive)
			git clone "${args[@]}" "$url" "$dir"
		fi
	fi
}

# mbedtls
if [ ! -d mbedtls ]; then
	mkdir mbedtls
	$WGET "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-$v_mbedtls/mbedtls-$v_mbedtls.tar.bz2" -O - | \
		tar -xj -C mbedtls --strip-components=1
fi

# dav1d
clone_pinned_sha dav1d https://github.com/videolan/dav1d.git "$v_ci_dav1d"

# libxml2
if [ ! -d libxml2 ]; then
	mkdir libxml2
	$WGET "https://gitlab.gnome.org/GNOME/libxml2/-/archive/v${v_libxml2}/libxml2-v${v_libxml2}.tar.gz" -O - | \
		tar -xz -C libxml2 --strip-components=1
fi

# libmysofa
clone_or_keep mysofa https://github.com/hoene/libmysofa.git "$v_mysofa"

# zimg
clone_or_keep zimg https://github.com/sekrit-twc/zimg.git "$v_zimg"

# ffmpeg
if [ ! -d ffmpeg ]; then
	args=()
	[ "$IN_CI" -eq 1 ] && args+=(--depth=1 -b "$v_ci_ffmpeg")
	git clone "${args[@]}" https://github.com/FFmpeg/FFmpeg.git ffmpeg
fi

# freetype2
if [ ! -d freetype2 ]; then
	git clone --depth=1 --recurse-submodules -b "VER-${v_freetype//./-}" \
		https://gitlab.freedesktop.org/freetype/freetype.git freetype2
fi

# fribidi
if [ ! -d fribidi ]; then
	mkdir fribidi
	$WGET "https://github.com/fribidi/fribidi/releases/download/v$v_fribidi/fribidi-$v_fribidi.tar.xz" -O - | \
		tar -xJ -C fribidi --strip-components=1
fi

# harfbuzz
if [ ! -d harfbuzz ]; then
	mkdir harfbuzz
	$WGET "https://github.com/harfbuzz/harfbuzz/releases/download/$v_harfbuzz/harfbuzz-$v_harfbuzz.tar.xz" -O - | \
		tar -xJ -C harfbuzz --strip-components=1
fi

# unibreak
if [ ! -d unibreak ]; then
	mkdir unibreak
	$WGET "https://github.com/adah1972/libunibreak/releases/download/libunibreak_${v_unibreak//./_}/libunibreak-${v_unibreak}.tar.gz" -O - | \
		tar -xz -C unibreak --strip-components=1
fi

# fontconfig
if [ ! -d fontconfig ]; then
	mkdir fontconfig
	$WGET "https://gitlab.freedesktop.org/fontconfig/fontconfig/-/archive/${v_fontconfig}/fontconfig-${v_fontconfig}.tar.gz" -O - | \
		tar -xz -C fontconfig --strip-components=1
fi

# libass
clone_pinned_sha libass https://github.com/libass/libass.git "$v_ci_libass"

# LuaJIT
clone_pinned_sha luajit https://github.com/LuaJIT/LuaJIT.git "$v_ci_luajit"

# MuJS (JavaScript scripting backend)
if [ ! -d mujs ]; then
	mkdir mujs
	$WGET "https://mujs.com/downloads/mujs-${v_mujs}.tar.gz" -O - | \
		tar -xz -C mujs --strip-components=1
fi

# Little-CMS 2
clone_or_keep lcms2 https://github.com/mm2/Little-CMS.git "$v_lcms2"

# Rubber Band
clone_or_keep rubberband https://github.com/breakfastquay/rubberband.git "$v_rubberband"

# uchardet
clone_or_keep uchardet https://gitlab.freedesktop.org/uchardet/uchardet.git "$v_uchardet"

# libarchive
clone_or_keep libarchive https://github.com/libarchive/libarchive.git "$v_libarchive"

# curl
if [ ! -d curl ]; then
	mkdir curl
	$WGET "https://curl.se/download/curl-$v_curl.tar.gz" -O - | \
		tar -xz -C curl --strip-components=1
fi

# shaderc (only needed for standard Vulkan variant)
if [ "$SKIP_SHADERC" -ne 1 ] && [ ! -d shaderc ]; then
	git clone --depth=1 -b "$v_shaderc" https://github.com/google/shaderc.git shaderc
	(cd shaderc && python3 utils/git-sync-deps)
fi

# libiconv (static fallback for Android API < 28 so uchardet stays enabled on no-vulkan)
if [ "$SKIP_LIBICONV" -ne 1 ] && [ ! -d libiconv ]; then
	mkdir libiconv
	iconv_tar="${TMPDIR:-/tmp}/libiconv-${v_libiconv}.tar.gz"
	fetched=0
	for url in \
		"https://mirrors.kernel.org/gnu/libiconv/libiconv-${v_libiconv}.tar.gz" \
		"https://mirror.freedif.org/GNU/libiconv/libiconv-${v_libiconv}.tar.gz" \
		"https://ftp.gnu.org/pub/gnu/libiconv/libiconv-${v_libiconv}.tar.gz"; do
		if curl -fsSL --retry 2 --connect-timeout 15 --max-time 90 "$url" -o "$iconv_tar"; then
			fetched=1
			break
		fi
		echo "Mirror failed ($url), trying next..." >&2
	done
	if [ "$fetched" -ne 1 ]; then
		rm -f "$iconv_tar"
		echo >&2 "Error: failed to download libiconv-${v_libiconv}.tar.gz from all mirrors"
		exit 1
	fi
	tar -xzf "$iconv_tar" -C libiconv --strip-components=1
	rm -f "$iconv_tar"
fi

# libplacebo
clone_pinned_sha libplacebo https://github.com/haasn/libplacebo.git "$v_ci_libplacebo" 1

# mpv
clone_pinned_sha mpv https://github.com/mpv-player/mpv.git "$v_ci_mpv"

# Mozilla CA bundle (HTTPS TLS verification)
if [ ! -f cacert.pem ]; then
	$WGET https://curl.se/ca/cacert.pem -O cacert.pem
fi

cd ..
