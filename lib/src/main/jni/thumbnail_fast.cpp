#include <android/bitmap.h>
#include <jni.h>
#include <algorithm>
#include <mutex>

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavcodec/jni.h>
    #include <libavformat/avformat.h>
    #include <libavutil/imgutils.h>
    #include <libswscale/swscale.h>
}

#include "jni_utils.h"
#include "log.h"

extern "C" {
    jni_func(void, setThumbnailJavaVM, jobject appctx);
    jni_func(void, clearThumbnailCache);
    jni_func(jobject, grabThumbnailFast, jstring jpath, jdouble position, jint dimension, jboolean use_hw_dec);
}

static std::mutex g_thumb_mutex;
static jobject g_thumb_appctx = nullptr;

jni_func(void, setThumbnailJavaVM, jobject appctx) {
    std::lock_guard<std::mutex> lock(g_thumb_mutex);
    JavaVM *vm = nullptr;
    if (env->GetJavaVM(&vm) == JNI_OK && vm) {
        av_jni_set_java_vm(vm, nullptr);
    }
    jobject old_appctx = g_thumb_appctx;
    g_thumb_appctx = appctx ? env->NewGlobalRef(appctx) : nullptr;
    if (g_thumb_appctx) {
        av_jni_set_android_app_ctx(g_thumb_appctx, nullptr);
    } else if (old_appctx) {
        av_jni_set_android_app_ctx(nullptr, nullptr);
    }
    if (old_appctx) {
        env->DeleteGlobalRef(old_appctx);
    }
    init_methods_cache(env);
}

jni_func(void, clearThumbnailCache) {
    // Stateless FFmpeg decoder opens and closes per request; reserved for API compatibility.
}

static const AVCodec *pick_decoder(AVCodecID codec_id, bool use_hw_dec) {
    if (use_hw_dec) {
        const char *mc_name = nullptr;
        switch (codec_id) {
        case AV_CODEC_ID_H264: mc_name = "h264_mediacodec"; break;
        case AV_CODEC_ID_HEVC: mc_name = "hevc_mediacodec"; break;
        case AV_CODEC_ID_VP8: mc_name = "vp8_mediacodec"; break;
        case AV_CODEC_ID_VP9: mc_name = "vp9_mediacodec"; break;
        case AV_CODEC_ID_AV1: mc_name = "av1_mediacodec"; break;
        case AV_CODEC_ID_MPEG4: mc_name = "mpeg4_mediacodec"; break;
        default: break;
        }
        if (mc_name) {
            const AVCodec *mc = avcodec_find_decoder_by_name(mc_name);
            if (mc) return mc;
        }
    }
    return avcodec_find_decoder(codec_id);
}

static jobject frame_to_bitmap(JNIEnv *env, AVFrame *frame, int max_dim) {
    if (!frame || frame->width <= 0 || frame->height <= 0 || max_dim <= 0) return nullptr;

    int src_w = frame->width;
    int src_h = frame->height;
    int dst_w = src_w;
    int dst_h = src_h;
    if (src_w >= src_h) {
        if (src_w > max_dim) {
            dst_w = max_dim;
            dst_h = std::max(1, static_cast<int>(static_cast<int64_t>(src_h) * max_dim / src_w));
        }
    } else {
        if (src_h > max_dim) {
            dst_h = max_dim;
            dst_w = std::max(1, static_cast<int>(static_cast<int64_t>(src_w) * max_dim / src_h));
        }
    }

    SwsContext *sws = sws_getContext(
        src_w, src_h, static_cast<AVPixelFormat>(frame->format),
        dst_w, dst_h, AV_PIX_FMT_RGBA,
        SWS_BILINEAR, nullptr, nullptr, nullptr);
    if (!sws) return nullptr;

    jobject cfg = env->GetStaticObjectField(android_graphics_Bitmap_Config, android_graphics_Bitmap_Config_ARGB_8888);
    jmethodID create_empty = env->GetStaticMethodID(
        android_graphics_Bitmap,
        "createBitmap",
        "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");
    jobject bitmap = env->CallStaticObjectMethod(android_graphics_Bitmap, create_empty, dst_w, dst_h, cfg);
    env->DeleteLocalRef(cfg);
    if (!bitmap) {
        sws_freeContext(sws);
        return nullptr;
    }

    AndroidBitmapInfo info{};
    void *pixels = nullptr;
    if (AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS ||
        AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS) {
        sws_freeContext(sws);
        env->DeleteLocalRef(bitmap);
        return nullptr;
    }

    uint8_t *dst_planes[4] = { static_cast<uint8_t *>(pixels), nullptr, nullptr, nullptr };
    int dst_stride[4] = { static_cast<int>(info.stride), 0, 0, 0 };
    sws_scale(sws, frame->data, frame->linesize, 0, src_h, dst_planes, dst_stride);

    AndroidBitmap_unlockPixels(env, bitmap);
    sws_freeContext(sws);
    return bitmap;
}

jni_func(jobject, grabThumbnailFast, jstring jpath, jdouble position, jint dimension, jboolean use_hw_dec) {
    if (!jpath || dimension <= 0) return nullptr;
    init_methods_cache(env);

    const char *path = env->GetStringUTFChars(jpath, nullptr);
    if (!path || path[0] == '\0') {
        if (path) env->ReleaseStringUTFChars(jpath, path);
        return nullptr;
    }

    AVFormatContext *fmt = nullptr;
    AVCodecContext *dec = nullptr;
    AVPacket *pkt = nullptr;
    AVFrame *frame = nullptr;
    jobject bitmap = nullptr;

    do {
        if (avformat_open_input(&fmt, path, nullptr, nullptr) < 0) break;
        if (avformat_find_stream_info(fmt, nullptr) < 0) break;

        int stream_idx = av_find_best_stream(fmt, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        if (stream_idx < 0) break;

        AVStream *st = fmt->streams[stream_idx];
        const AVCodec *codec = pick_decoder(st->codecpar->codec_id, use_hw_dec == JNI_TRUE);
        if (!codec) break;

        dec = avcodec_alloc_context3(codec);
        if (!dec) break;
        if (avcodec_parameters_to_context(dec, st->codecpar) < 0) break;

        // Avoid spawning excessive threads during parallel thumbnail bursts
        dec->thread_count = 2;
        if (avcodec_open2(dec, codec, nullptr) < 0) {
            if (use_hw_dec == JNI_TRUE) {
                avcodec_free_context(&dec);
                const AVCodec *sw = avcodec_find_decoder(st->codecpar->codec_id);
                if (!sw) break;
                dec = avcodec_alloc_context3(sw);
                if (!dec || avcodec_parameters_to_context(dec, st->codecpar) < 0) break;
                dec->thread_count = 2;
                if (avcodec_open2(dec, sw, nullptr) < 0) break;
            } else {
                break;
            }
        }

        if (position > 0.0 && st->time_base.den > 0) {
            int64_t ts = static_cast<int64_t>(position / av_q2d(st->time_base));
            if (av_seek_frame(fmt, stream_idx, ts, AVSEEK_FLAG_BACKWARD) >= 0) {
                avcodec_flush_buffers(dec);
            }
        }

        pkt = av_packet_alloc();
        frame = av_frame_alloc();
        if (!pkt || !frame) break;

        bool got_frame = false;
        int packets_read = 0;
        constexpr int kMaxPackets = 250;
        while (!got_frame && packets_read < kMaxPackets && av_read_frame(fmt, pkt) >= 0) {
            if (pkt->stream_index == stream_idx) {
                ++packets_read;
                if (avcodec_send_packet(dec, pkt) >= 0) {
                    if (avcodec_receive_frame(dec, frame) == 0) {
                        got_frame = true;
                    }
                }
            }
            av_packet_unref(pkt);
        }

        if (!got_frame) {
            avcodec_send_packet(dec, nullptr);
            if (avcodec_receive_frame(dec, frame) == 0) {
                got_frame = true;
            }
        }

        if (got_frame) {
            bitmap = frame_to_bitmap(env, frame, dimension);
        }
    } while (false);

    if (frame) av_frame_free(&frame);
    if (pkt) av_packet_free(&pkt);
    if (dec) avcodec_free_context(&dec);
    if (fmt) avformat_close_input(&fmt);
    env->ReleaseStringUTFChars(jpath, path);

    return bitmap;
}
