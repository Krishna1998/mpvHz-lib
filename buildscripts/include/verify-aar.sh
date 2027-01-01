#!/bin/bash -e

# Automated contract verification for built mpvHz-lib AARs.
# Usage: verify-aar.sh <path-to-aar> <standard|no-vulkan>

AAR="$1"
VARIANT="$2"

if [ -z "$AAR" ] || [ ! -f "$AAR" ]; then
	echo "ERROR: AAR not found: $AAR" >&2
	exit 1
fi
if [ "$VARIANT" != "standard" ] && [ "$VARIANT" != "no-vulkan" ]; then
	echo "ERROR: Invalid variant: $VARIANT" >&2
	exit 1
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
unzip -q "$AAR" -d "$TMP"

echo "==> Verifying $AAR ($VARIANT)"

# 1. Verify ABIs & shared libraries
ABIS=(arm64-v8a armeabi-v7a x86 x86_64)
REQUIRED_SOS=(libmpv.so libplayer.so libavcodec.so libavformat.so libavfilter.so libavutil.so libswscale.so libswresample.so libc++_shared.so)

for abi in "${ABIS[@]}"; do
	abi_dir="$TMP/jni/$abi"
	if [ ! -d "$abi_dir" ]; then
		echo "ERROR: Missing ABI directory: jni/$abi" >&2
		exit 1
	fi
	if [ -e "$abi_dir/libavdevice.so" ]; then
		echo "ERROR: Unexpected libavdevice.so found in jni/$abi" >&2
		exit 1
	fi
	for so in "${REQUIRED_SOS[@]}"; do
		path="$abi_dir/$so"
		if [ ! -f "$path" ]; then
			echo "ERROR: Missing $so in jni/$abi" >&2
			exit 1
		fi
		# Check 16 KB ELF LOAD alignment on 64-bit ABIs (Android 15+ requirement; POSIX-safe)
		if [ "$abi" == "arm64-v8a" ] || [ "$abi" == "x86_64" ]; then
			while read -r align; do
				[ -z "$align" ] && continue
				if [ "$((align))" -lt 16384 ]; then
					echo "ERROR: $abi/$so has LOAD alignment < 16KB ($align)" >&2
					exit 1
				fi
			done < <(readelf -lW "$path" | awk '$1=="LOAD" {print $NF}')
		fi
		# Ensure debug info was stripped
		if readelf -SW "$path" | grep -q '\.debug_info'; then
			echo "ERROR: $abi/$so still contains .debug_info (unstripped)" >&2
			exit 1
		fi
	done

	# Variant Vulkan linkage check
	if readelf -d "$abi_dir/libmpv.so" | grep -q 'libvulkan\.so'; then
		if [ "$VARIANT" == "no-vulkan" ]; then
			echo "ERROR: no-vulkan $abi/libmpv.so unexpectedly links libvulkan.so" >&2
			exit 1
		fi
	else
		if [ "$VARIANT" == "standard" ]; then
			echo "ERROR: standard $abi/libmpv.so is missing libvulkan.so dependency" >&2
			exit 1
		fi
	fi
done

# 2. Verify CA certificate bundle
ca="$TMP/assets/cacert.pem"
if [ ! -f "$ca" ] || [ "$(wc -c < "$ca")" -lt 50000 ] || ! grep -q 'BEGIN CERTIFICATE' "$ca"; then
	echo "ERROR: assets/cacert.pem missing or invalid" >&2
	exit 1
fi

# 3. Verify classes.jar surface
jar="$TMP/classes.jar"
if [ ! -f "$jar" ]; then
	echo "ERROR: classes.jar missing" >&2
	exit 1
fi
entries="$(unzip -Z1 "$jar")"
for cls in \
	"is/xyz/mpv/MPVLib.class" \
	"is/xyz/mpv/MPVNode.class" \
	"is/xyz/mpv/FastThumbnails.class" \
	"is/xyz/mpv/KeyMappingKt.class" \
	"is/xyz/mpv/Utils.class"; do
	if ! echo "$entries" | grep -qxF "$cls"; then
		echo "ERROR: Missing expected class in classes.jar: $cls" >&2
		exit 1
	fi
done
if echo "$entries" | grep -qxF "is/xyz/mpv/BaseMPVView.class"; then
	echo "ERROR: Unexpected BaseMPVView.class found in classes.jar" >&2
	exit 1
fi

echo "==> AAR verification PASSED ($VARIANT)"
