APP_ABI :=
ifneq ($(PREFIX32),)
APP_ABI += armeabi-v7a
endif
ifneq ($(PREFIX64),)
APP_ABI += arm64-v8a
endif
ifneq ($(PREFIX_X64),)
APP_ABI += x86_64
endif
ifneq ($(PREFIX_X86),)
APP_ABI += x86
endif

MPV_API_LEVEL ?= 28
APP_PLATFORM := android-$(MPV_API_LEVEL)
APP_STL := c++_shared
APP_SUPPORT_FLEXIBLE_PAGE_SIZES := true
