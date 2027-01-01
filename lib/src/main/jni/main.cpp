#include <jni.h>
#include <locale.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <atomic>
#include <vector>

#include <mpv/client.h>

extern "C" {
    #include <libavcodec/jni.h>
    #include <libavutil/avutil.h>
}
#include <libplacebo/config.h>

#include "event.h"
#include "globals.h"
#include "jni_utils.h"
#include "log.h"
#include "mpv_node.h"

extern "C" {
    jni_func(void, create, jobject appctx);
    jni_func(void, init);
    jni_func(void, destroy);
    jni_func(void, command, jobjectArray jarray);
    jni_func(jobject, commandNode, jobjectArray jarray);
    jni_func(jobjectArray, getNativeVersions);
}

JavaVM *g_vm = nullptr;
mpv_handle *g_mpv = nullptr;
std::atomic<bool> g_event_thread_request_exit(false);

static pthread_t event_thread_id;
static bool event_thread_running = false;
static jobject global_appctx = nullptr;

static void prepare_environment(JNIEnv *env, jobject appctx) {
    setlocale(LC_NUMERIC, "C");

    g_vm = nullptr;
    env->GetJavaVM(&g_vm);
    if (!g_vm) die("failed to get jvm");

    av_jni_set_java_vm(g_vm, nullptr);

    jobject old_appctx = global_appctx;
    global_appctx = appctx ? env->NewGlobalRef(appctx) : nullptr;
    if (global_appctx) {
        av_jni_set_android_app_ctx(global_appctx, nullptr);
    } else if (old_appctx) {
        av_jni_set_android_app_ctx(nullptr, nullptr);
    }
    if (old_appctx) {
        env->DeleteGlobalRef(old_appctx);
    }

    init_methods_cache(env);
}

jni_func(void, create, jobject appctx) {
    if (g_mpv) {
        ALOGW("mpv already created; ignoring duplicate create()");
        return;
    }
    prepare_environment(env, appctx);

    g_mpv = mpv_create();
    if (!g_mpv) die("mpv_create() failed");

    mpv_request_log_messages(g_mpv, "terminal-default");
    mpv_set_option_string(g_mpv, "msg-level", "all=v");
}

jni_func(void, init) {
    if (!g_mpv) die("mpv is not created");

    if (mpv_initialize(g_mpv) < 0) die("mpv_initialize() failed");

    g_event_thread_request_exit = false;
    if (pthread_create(&event_thread_id, nullptr, event_thread, nullptr) != 0) {
        die("failed to start mpv event thread");
    }
    event_thread_running = true;
    pthread_setname_np(event_thread_id, "mpv_event");
}

jni_func(void, destroy) {
    if (!g_mpv) return;

    if (event_thread_running) {
        g_event_thread_request_exit = true;
        mpv_wakeup(g_mpv);
        pthread_join(event_thread_id, nullptr);
        event_thread_running = false;
    }

    mpv_terminate_destroy(g_mpv);
    g_mpv = nullptr;
}

jni_func(void, command, jobjectArray jarray) {
    CHECK_MPV_INIT();
    if (!jarray) return;

    jsize len = env->GetArrayLength(jarray);
    std::vector<jstring> strings(len, nullptr);
    std::vector<const char *> args(len + 1, nullptr);

    for (jsize i = 0; i < len; ++i) {
        strings[i] = reinterpret_cast<jstring>(env->GetObjectArrayElement(jarray, i));
        args[i] = strings[i] ? env->GetStringUTFChars(strings[i], nullptr) : "";
    }

    mpv_command(g_mpv, args.data());

    for (jsize i = 0; i < len; ++i) {
        if (strings[i]) {
            env->ReleaseStringUTFChars(strings[i], args[i]);
            env->DeleteLocalRef(strings[i]);
        }
    }
}

jni_func(jobject, commandNode, jobjectArray jarray) {
    CHECK_MPV_INIT();
    init_methods_cache(env);
    if (!jarray) return nullptr;

    jsize len = env->GetArrayLength(jarray);
    std::vector<jstring> strings(len, nullptr);
    std::vector<const char *> cargs(len, nullptr);
    std::vector<mpv_node> nodes(len);

    for (jsize i = 0; i < len; ++i) {
        strings[i] = reinterpret_cast<jstring>(env->GetObjectArrayElement(jarray, i));
        cargs[i] = strings[i] ? env->GetStringUTFChars(strings[i], nullptr) : "";
        nodes[i].format = MPV_FORMAT_STRING;
        nodes[i].u.string = const_cast<char *>(cargs[i]);
    }

    mpv_node_list list{};
    list.num = len;
    list.values = nodes.data();
    mpv_node cmd{};
    cmd.format = MPV_FORMAT_NODE_ARRAY;
    cmd.u.list = &list;

    mpv_node result{};
    int rc = mpv_command_node(g_mpv, &cmd, &result);

    for (jsize i = 0; i < len; ++i) {
        if (strings[i]) {
            env->ReleaseStringUTFChars(strings[i], cargs[i]);
            env->DeleteLocalRef(strings[i]);
        }
    }

    if (rc < 0) {
        ALOGE("mpv_command_node failed: %s", mpv_error_string(rc));
        return nullptr;
    }

    jobject jresult = mpv_node_to_java(env, &result);
    mpv_free_node_contents(&result);
    return jresult;
}

jni_func(jobjectArray, getNativeVersions) {
    init_methods_cache(env);
    unsigned long api = mpv_client_api_version();
    char mpv_ver[64];
    snprintf(mpv_ver, sizeof(mpv_ver), "client-api %lu.%lu", api >> 16, api & 0xFFFF);

    char placebo_ver[32];
    snprintf(placebo_ver, sizeof(placebo_ver), "%d.%d", PL_MAJOR_VER, PL_API_VER);

    jobjectArray out = env->NewObjectArray(3, java_String, nullptr);
    jstring j_mpv = new_safe_utf8_string(env, mpv_ver);
    jstring j_ffmpeg = new_safe_utf8_string(env, av_version_info());
    jstring j_placebo = new_safe_utf8_string(env, placebo_ver);
    env->SetObjectArrayElement(out, 0, j_mpv);
    env->SetObjectArrayElement(out, 1, j_ffmpeg);
    env->SetObjectArrayElement(out, 2, j_placebo);
    env->DeleteLocalRef(j_mpv);
    env->DeleteLocalRef(j_ffmpeg);
    env->DeleteLocalRef(j_placebo);
    return out;
}
