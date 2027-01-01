#include <android/bitmap.h>
#include <jni.h>
#include <mpv/client.h>
#include <cstring>
#include <string>

extern "C" {
    #include <libswscale/swscale.h>
}

#include "globals.h"
#include "jni_utils.h"
#include "log.h"

extern "C" {
    jni_func(jobject, grabThumbnail, jint dimension);
}

static inline mpv_node make_node_str(const char *s) {
    mpv_node r{};
    r.format = MPV_FORMAT_STRING;
    r.u.string = const_cast<char *>(s);
    return r;
}

jni_func(jobject, grabThumbnail, jint dimension) {
    CHECK_MPV_INIT();
    if (dimension <= 0) return nullptr;

    mpv_node result{};
    mpv_node c_args[2] = { make_node_str("screenshot-raw"), make_node_str("video") };
    mpv_node_list c_array{};
    c_array.num = 2;
    c_array.values = c_args;
    mpv_node c{};
    c.format = MPV_FORMAT_NODE_ARRAY;
    c.u.list = &c_array;

    if (mpv_command_node(g_mpv, &c, &result) < 0) {
        ALOGE("screenshot-raw command failed");
        return nullptr;
    }

    int w = 0, h = 0, stride = 0;
    bool format_ok = false;
    mpv_byte_array *data = nullptr;

    if (result.format == MPV_FORMAT_NODE_MAP && result.u.list) {
        for (int i = 0; i < result.u.list->num; ++i) {
            std::string key(result.u.list->keys[i]);
            const mpv_node *val = &result.u.list->values[i];
            if (key == "w" && val->format == MPV_FORMAT_INT64) w = static_cast<int>(val->u.int64);
            else if (key == "h" && val->format == MPV_FORMAT_INT64) h = static_cast<int>(val->u.int64);
            else if (key == "stride" && val->format == MPV_FORMAT_INT64) stride = static_cast<int>(val->u.int64);
            else if (key == "format" && val->format == MPV_FORMAT_STRING) format_ok = strcmp(val->u.string, "bgr0") == 0;
            else if (key == "data" && val->format == MPV_FORMAT_BYTE_ARRAY) data = val->u.ba;
        }
    }

    if (w <= 0 || h <= 0 || stride <= 0 || !format_ok || !data || !data->data) {
        mpv_free_node_contents(&result);
        return nullptr;
    }

    int crop_left = 0, crop_top = 0, new_w = w, new_h = h;
    if (w > h) {
        crop_left = (w - h) / 2;
        new_w = h;
    } else {
        crop_top = (h - w) / 2;
        new_h = w;
    }

    uint8_t *src = static_cast<uint8_t *>(data->data) + crop_left * 4 + stride * crop_top;
    SwsContext *ctx = sws_getContext(
        new_w, new_h, AV_PIX_FMT_BGR0,
        dimension, dimension, AV_PIX_FMT_RGB32,
        SWS_BICUBIC, nullptr, nullptr, nullptr);
    if (!ctx) {
        mpv_free_node_contents(&result);
        return nullptr;
    }

    jintArray arr = env->NewIntArray(dimension * dimension);
    jint *scaled = env->GetIntArrayElements(arr, nullptr);
    uint8_t *src_p[4] = { src };
    uint8_t *dst_p[4] = { reinterpret_cast<uint8_t *>(scaled) };
    int src_stride[4] = { stride };
    int dst_stride[4] = { static_cast<int>(sizeof(jint)) * dimension };
    sws_scale(ctx, src_p, src_stride, 0, new_h, dst_p, dst_stride);
    sws_freeContext(ctx);
    mpv_free_node_contents(&result);
    env->ReleaseIntArrayElements(arr, scaled, 0);

    jobject cfg = env->GetStaticObjectField(android_graphics_Bitmap_Config, android_graphics_Bitmap_Config_ARGB_8888);
    jobject bitmap = env->CallStaticObjectMethod(
        android_graphics_Bitmap, android_graphics_Bitmap_createBitmap,
        arr, dimension, dimension, cfg);
    env->DeleteLocalRef(arr);
    env->DeleteLocalRef(cfg);
    return bitmap;
}
