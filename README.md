# mpvHz-lib

Custom, stripped Android `libmpv` AAR library repository built directly on top of upstream [`mpv-android`](https://github.com/mpv-android/mpv-android) buildscripts.  
Preserves drop-in `is.xyz.mpv` package compatibility (`MPVLib`, `MPVNode`, `FastThumbnails`, `KeyMapping`, `Utils`) with **no** `BaseMPVView` or demo UI classes.

## Variants & ABIs

- **`standard`** (`mpvHz-lib-<version>.aar`, API 28+): Vulkan (`libplacebo` + `shaderc`) + OpenGL ES
- **`no-vulkan`** (`mpvHz-lib-no-vulkan-<version>.aar`, API 24+): OpenGL ES only (no `libvulkan.so` dependency)
- **ABIs:** `arm64-v8a`, `armeabi-v7a`, `x86`, `x86_64`
- **Stripping:** Enabled in FFmpeg (`--enable-stripping`) and via `llvm-strip --strip-unneeded` across all packaged `.so` files.
- **Page alignment:** Built with `-Wl,-z,max-page-size=16384` and `APP_SUPPORT_FLEXIBLE_PAGE_SIZES := true`.

## Enabled Libraries & Features

- **Video / Render:** `libmpv`, `libplacebo`, `lcms2`, `gl`, `egl-android`, `android-media-ndk`, `mediacodec`, `jni`, `libdav1d`, `zimg`, `vulkan` + `shaderc` (`standard` only)
- **Audio:** `aaudio`, `opensles`, `audiotrack`, `rubberband`, `libmysofa`
- **Subtitles / Text:** `libass` (`freetype2`, `fontconfig`, `fribidi`, `harfbuzz`, `unibreak`), `uchardet`, `iconv` (API 28+)
- **Scripting:** `luajit` (Lua 5.1/JIT), `mujs` (JavaScript)
- **Network / Containers / Archives:** `mbedtls` (+ `assets/cacert.pem`), `libxml2`, `libcurl`, `libarchive`
- **FFmpeg Encoders / Muxers:** `mjpeg`, `png` encoders; `mov`, `matroska`, `mpegts` muxers

## Explicitly Dropped

- `libbluray`, `dvdnav` / `libdvdread`, `dvda`, `dvbin`
- `libaribcaption`
- `cplugins`, `libavdevice`
- `BaseMPVView` and upstream demo UI classes
- `--disable-stripping`

## Building

Run on Linux (x86_64) or via GitHub Actions (`.github/workflows/build.yml`):

```bash
# 1. Fetch Android SDK/NDK & sources
buildscripts/include/download-sdk.sh
buildscripts/include/download-deps.sh

# 2. Build one variant + arch
buildscripts/buildall.sh --variant standard --arch arm64
buildscripts/buildall.sh --variant no-vulkan --arch arm64

# 3. Release via git tag
git tag v1.0.0 && git push origin v1.0.0
```

> **Note:** Cross-compiling `armv7l` / `x86` LuaJIT on an x86_64 Linux host requires `gcc-multilib`.

## Kotlin / Java Public Surface (`is.xyz.mpv`)

- `MPVLib` (`create`, `init`, `destroy`, `attachSurface`, `detachSurface`, `command`, `commandNode`, `setOptionString`, `observeProperty`, typed `get/setProperty*`, `grabThumbnail`, `grabThumbnailFast`, `setThumbnailJavaVM`, `clearThumbnailCache`, `getNativeVersions`, `EventObserver`, `LogObserver`, `MpvEvent`, `MpvFormat`, `MpvLogLevel`)
- `MPVNode` (sealed hierarchy + `as*()`, `get()`, `keys()`, `size()`, `isEmpty()`, `toJson()`)
- `FastThumbnails` (`initialize`, `isInitialized`, `clearCache`, `generate`, `generateAsync`, `generateMultiple`, `generateMultipleAsync`, `benchmark`)
- `KeyMapping` (`Map<Int, String>`)
- `Utils` (`copyAssets`, `findRealPath`, `convertDp`, `prettyTime`, `getScreenBrightness`, `getStorageVolumes`, `fileBasename`, `getParcelableArray`, `isXLargeTablet`, `MEDIA_EXTENSIONS`, `PROTOCOLS`, `VERSIONS`)
