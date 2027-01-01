#!/bin/bash -e

## Dependency versions (pinned for reproducible builds)
# Keep v_ndk and v_ndk_n in sync.

v_sdk=11076708_latest
v_ndk=r30
v_ndk_n=30.0.16248370
v_sdk_platform=36
v_sdk_build_tools=36.0.0

# Core media & subtitle stack (from upstream mpv-android)
v_unibreak=8.0.1
v_harfbuzz=15.2.0
v_fribidi=1.0.18
v_freetype=2.15.0
v_mbedtls=3.6.8
v_libxml2=2.15.4
v_fontconfig=2.18.4
v_curl=8.23.0

# Additional mpvHz-lib stack
v_luajit_branch=v2.1
v_mujs=1.3.7
v_rubberband=v4.0.0
v_mysofa=v1.3.5
v_zimg=release-3.0.6
v_lcms2=lcms2.20
v_uchardet=v0.0.8
v_libarchive=v3.8.12
v_shaderc=v2026.5

## Pinned git revisions for CI stability
v_ci_ffmpeg=n9.1

## Dependency tree
dep_mbedtls=()
dep_dav1d=()
dep_libxml2=()
dep_mysofa=()
dep_zimg=()
dep_ffmpeg=(mbedtls dav1d libxml2 mysofa zimg)

dep_freetype2=()
dep_fontconfig=(libxml2 freetype2)
dep_fribidi=()
dep_harfbuzz=()
dep_unibreak=()
dep_libass=(freetype2 fontconfig fribidi harfbuzz unibreak)

dep_luajit=()
dep_mujs=()
dep_lcms2=()
dep_rubberband=()
dep_uchardet=()
dep_libarchive=()
dep_curl=(mbedtls)
dep_shaderc=()
dep_libplacebo=(lcms2 shaderc) # overridden to (lcms2) when variant=no-vulkan

dep_mpv=(ffmpeg libass luajit mujs libplacebo lcms2 rubberband uchardet libarchive curl zimg)
dep_mpv_lib=(mpv)

## CI cache key identifier
ci_tarball_prefix="mpvhz-prefix-n${v_ndk}-lj${v_luajit_branch}-mj${v_mujs}-rb${v_rubberband}-ms${v_mysofa}-z${v_zimg}-lc${v_lcms2}-uc${v_uchardet}-la${v_libarchive}-sh${v_shaderc}-u${v_unibreak}-h${v_harfbuzz}-fr${v_fribidi}-ft${v_freetype}-x${v_libxml2}-fo${v_fontconfig}-m${v_mbedtls}-c${v_curl}-ff${v_ci_ffmpeg}"
