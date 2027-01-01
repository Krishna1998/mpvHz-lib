#include <jni.h>
#include <mpv/client.h>

#include "globals.h"
#include "jni_utils.h"
#include "log.h"
#include "mpv_node.h"

static const char *end_file_reason_name(mpv_end_file_reason reason) {
    switch (reason) {
    case MPV_END_FILE_REASON_EOF: return "eof";
    case MPV_END_FILE_REASON_STOP: return "stop";
    case MPV_END_FILE_REASON_QUIT: return "quit";
    case MPV_END_FILE_REASON_ERROR: return "error";
    case MPV_END_FILE_REASON_REDIRECT: return "redirect";
    default: return "unknown";
    }
}

static void send_property_update(JNIEnv *env, mpv_event_property *prop) {
    jstring jprop = new_safe_utf8_string(env, prop->name);
    switch (prop->format) {
    case MPV_FORMAT_NONE:
        env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_eventProperty_S, jprop);
        break;
    case MPV_FORMAT_FLAG:
        env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_eventProperty_Sb, jprop,
            static_cast<jboolean>(*static_cast<int *>(prop->data) != 0));
        break;
    case MPV_FORMAT_INT64:
        env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_eventProperty_Sl, jprop,
            static_cast<jlong>(*static_cast<int64_t *>(prop->data)));
        break;
    case MPV_FORMAT_DOUBLE:
        env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_eventProperty_Sd, jprop,
            static_cast<jdouble>(*static_cast<double *>(prop->data)));
        break;
    case MPV_FORMAT_STRING: {
        jstring jval = new_safe_utf8_string(env, *static_cast<const char **>(prop->data));
        env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_eventProperty_SS, jprop, jval);
        env->DeleteLocalRef(jval);
        break;
    }
    case MPV_FORMAT_NODE:
    case MPV_FORMAT_NODE_ARRAY:
    case MPV_FORMAT_NODE_MAP:
    case MPV_FORMAT_BYTE_ARRAY: {
        jobject jnode = mpv_node_to_java(env, static_cast<const mpv_node *>(prop->data));
        env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_eventProperty_SN, jprop, jnode);
        if (jnode && jnode != mpv_MPVNode_None_INSTANCE) {
            env->DeleteLocalRef(jnode);
        }
        break;
    }
    default:
        ALOGV("Unhandled property format: %d", prop->format);
        break;
    }
    env->DeleteLocalRef(jprop);
}

static jobject build_end_file_node(JNIEnv *env, const mpv_event_end_file *ef) {
    if (!ef) return mpv_MPVNode_None_INSTANCE;
    jobject map = env->NewObject(java_HashMap, java_HashMap_init, 3);

    auto put = [&](const char *key, jobject val) {
        jstring jkey = env->NewStringUTF(key);
        jobject prev = env->CallObjectMethod(map, java_HashMap_put, jkey, val);
        if (prev) env->DeleteLocalRef(prev);
        env->DeleteLocalRef(jkey);
        if (val && val != mpv_MPVNode_None_INSTANCE) env->DeleteLocalRef(val);
    };

    jstring jreason = env->NewStringUTF(end_file_reason_name(ef->reason));
    jobject reason_node = env->NewObject(mpv_MPVNode_StringNode, mpv_MPVNode_StringNode_init, jreason);
    env->DeleteLocalRef(jreason);
    put("reason", reason_node);

    jobject err_node = env->NewObject(mpv_MPVNode_IntNode, mpv_MPVNode_IntNode_init, static_cast<jlong>(ef->error));
    put("error", err_node);

    if (ef->error < 0) {
        jstring jerr = new_safe_utf8_string(env, mpv_error_string(ef->error));
        jobject err_str_node = env->NewObject(mpv_MPVNode_StringNode, mpv_MPVNode_StringNode_init, jerr);
        env->DeleteLocalRef(jerr);
        put("file_error", err_str_node);
    }

    jobject map_node = env->NewObject(mpv_MPVNode_MapNode, mpv_MPVNode_MapNode_init, map);
    env->DeleteLocalRef(map);
    return map_node;
}

static void send_event(JNIEnv *env, mpv_event *ev) {
    jobject data = mpv_MPVNode_None_INSTANCE;
    if (ev->event_id == MPV_EVENT_END_FILE) {
        data = build_end_file_node(env, static_cast<const mpv_event_end_file *>(ev->data));
    }
    env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_event_IN, ev->event_id, data);
    if (data && data != mpv_MPVNode_None_INSTANCE) {
        env->DeleteLocalRef(data);
    }
}

static void send_log_message(JNIEnv *env, mpv_event_log_message *msg) {
    jstring jprefix = new_safe_utf8_string(env, msg->prefix);
    jstring jtext = new_safe_utf8_string(env, msg->text);
    env->CallStaticVoidMethod(mpv_MPVLib, mpv_MPVLib_logMessage_SiS,
        jprefix, static_cast<jint>(msg->log_level), jtext);
    env->DeleteLocalRef(jprefix);
    env->DeleteLocalRef(jtext);
}

void *event_thread(void *) {
    JNIEnv *env = nullptr;
    if (!acquire_jni_env(g_vm, &env) || !env) {
        die("failed to acquire JNIEnv on event thread");
    }

    while (true) {
        mpv_event *ev = mpv_wait_event(g_mpv, -1.0);
        if (g_event_thread_request_exit) break;
        if (!ev || ev->event_id == MPV_EVENT_NONE) continue;

        switch (ev->event_id) {
        case MPV_EVENT_LOG_MESSAGE:
            send_log_message(env, static_cast<mpv_event_log_message *>(ev->data));
            break;
        case MPV_EVENT_PROPERTY_CHANGE:
            send_property_update(env, static_cast<mpv_event_property *>(ev->data));
            break;
        default:
            send_event(env, ev);
            break;
        }
    }

    g_vm->DetachCurrentThread();
    return nullptr;
}
