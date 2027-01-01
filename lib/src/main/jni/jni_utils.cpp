#define UTIL_EXTERN
#include "jni_utils.h"

#include <string>
#include <mutex>

bool acquire_jni_env(JavaVM *vm, JNIEnv **env) {
    int ret = vm->GetEnv(reinterpret_cast<void **>(env), JNI_VERSION_1_6);
    if (ret == JNI_EDETACHED) {
        return vm->AttachCurrentThread(env, nullptr) == 0;
    }
    return ret == JNI_OK;
}

static bool is_valid_modified_utf8_byte_seq(const unsigned char *s) {
    while (*s) {
        unsigned char c = *s;
        if (c < 0x80) {
            ++s;
        } else if (c >= 0xC2 && c <= 0xDF && (s[1] & 0xC0) == 0x80) {
            s += 2;
        } else if (c >= 0xE0 && c <= 0xEF && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
            s += 3;
        } else {
            // 4-byte UTF-8 or malformed bytes: sanitize instead of crashing ART CheckJNI
            return false;
        }
    }
    return true;
}

jstring new_safe_utf8_string(JNIEnv *env, const char *str) {
    if (!str) return env->NewStringUTF("");
    const auto *u = reinterpret_cast<const unsigned char *>(str);
    if (is_valid_modified_utf8_byte_seq(u)) {
        return env->NewStringUTF(str);
    }
    // Convert standard UTF-8 (including 4-byte emojis) to UTF-16 jchar cleanly
    std::u16string out;
    const unsigned char *p = u;
    while (*p) {
        uint32_t cp = 0xFFFD;
        if (*p < 0x80) {
            cp = *p++;
        } else if ((*p & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80) {
            cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F);
            p += 2;
        } else if ((*p & 0xF0) == 0xE0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
            cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            p += 3;
        } else if ((*p & 0xF8) == 0xF0 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
            cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
            p += 4;
        } else {
            ++p;
        }
        if (cp <= 0xFFFF) {
            out.push_back(static_cast<char16_t>(cp));
        } else if (cp <= 0x10FFFF) {
            cp -= 0x10000;
            out.push_back(static_cast<char16_t>(0xD800 + (cp >> 10)));
            out.push_back(static_cast<char16_t>(0xDC00 + (cp & 0x3FF)));
        } else {
            out.push_back(static_cast<char16_t>(0xFFFD));
        }
    }
    return env->NewString(reinterpret_cast<const jchar *>(out.data()), static_cast<jsize>(out.size()));
}

void init_methods_cache(JNIEnv *env) {
    static std::mutex cache_mutex;
    static bool initialized = false;
    std::lock_guard<std::mutex> lock(cache_mutex);
    if (initialized) return;

    #define FIND_CLASS(name) reinterpret_cast<jclass>(env->NewGlobalRef(env->FindClass(name)))

    java_Integer = FIND_CLASS("java/lang/Integer");
    java_Integer_init = env->GetMethodID(java_Integer, "<init>", "(I)V");
    java_Double = FIND_CLASS("java/lang/Double");
    java_Double_init = env->GetMethodID(java_Double, "<init>", "(D)V");
    java_Boolean = FIND_CLASS("java/lang/Boolean");
    java_Boolean_init = env->GetMethodID(java_Boolean, "<init>", "(Z)V");
    java_Long = FIND_CLASS("java/lang/Long");
    java_Long_init = env->GetMethodID(java_Long, "<init>", "(J)V");
    java_String = FIND_CLASS("java/lang/String");

    java_HashMap = FIND_CLASS("java/util/HashMap");
    java_HashMap_init = env->GetMethodID(java_HashMap, "<init>", "(I)V");
    java_HashMap_put = env->GetMethodID(java_HashMap, "put", "(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;");

    java_Map = FIND_CLASS("java/util/Map");
    java_Map_entrySet = env->GetMethodID(java_Map, "entrySet", "()Ljava/util/Set;");
    java_Set = FIND_CLASS("java/util/Set");
    java_Set_iterator = env->GetMethodID(java_Set, "iterator", "()Ljava/util/Iterator;");
    java_Iterator = FIND_CLASS("java/util/Iterator");
    java_Iterator_hasNext = env->GetMethodID(java_Iterator, "hasNext", "()Z");
    java_Iterator_next = env->GetMethodID(java_Iterator, "next", "()Ljava/lang/Object;");
    java_Map_Entry = FIND_CLASS("java/util/Map$Entry");
    java_Map_Entry_getKey = env->GetMethodID(java_Map_Entry, "getKey", "()Ljava/lang/Object;");
    java_Map_Entry_getValue = env->GetMethodID(java_Map_Entry, "getValue", "()Ljava/lang/Object;");

    android_graphics_Bitmap = FIND_CLASS("android/graphics/Bitmap");
    android_graphics_Bitmap_createBitmap = env->GetStaticMethodID(
        android_graphics_Bitmap,
        "createBitmap",
        "([IIILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");
    android_graphics_Bitmap_Config = FIND_CLASS("android/graphics/Bitmap$Config");
    android_graphics_Bitmap_Config_ARGB_8888 = env->GetStaticFieldID(
        android_graphics_Bitmap_Config,
        "ARGB_8888",
        "Landroid/graphics/Bitmap$Config;");

    mpv_MPVLib = FIND_CLASS("is/xyz/mpv/MPVLib");
    mpv_MPVLib_eventProperty_S = env->GetStaticMethodID(mpv_MPVLib, "eventProperty", "(Ljava/lang/String;)V");
    mpv_MPVLib_eventProperty_Sb = env->GetStaticMethodID(mpv_MPVLib, "eventProperty", "(Ljava/lang/String;Z)V");
    mpv_MPVLib_eventProperty_Sl = env->GetStaticMethodID(mpv_MPVLib, "eventProperty", "(Ljava/lang/String;J)V");
    mpv_MPVLib_eventProperty_Sd = env->GetStaticMethodID(mpv_MPVLib, "eventProperty", "(Ljava/lang/String;D)V");
    mpv_MPVLib_eventProperty_SS = env->GetStaticMethodID(mpv_MPVLib, "eventProperty", "(Ljava/lang/String;Ljava/lang/String;)V");
    mpv_MPVLib_eventProperty_SN = env->GetStaticMethodID(mpv_MPVLib, "eventProperty", "(Ljava/lang/String;Lis/xyz/mpv/MPVNode;)V");
    mpv_MPVLib_event_IN = env->GetStaticMethodID(mpv_MPVLib, "event", "(ILis/xyz/mpv/MPVNode;)V");
    mpv_MPVLib_logMessage_SiS = env->GetStaticMethodID(mpv_MPVLib, "logMessage", "(Ljava/lang/String;ILjava/lang/String;)V");

    mpv_MPVNode = FIND_CLASS("is/xyz/mpv/MPVNode");
    mpv_MPVNode_None = FIND_CLASS("is/xyz/mpv/MPVNode$None");
    jfieldID none_field = env->GetStaticFieldID(mpv_MPVNode_None, "INSTANCE", "Lis/xyz/mpv/MPVNode$None;");
    mpv_MPVNode_None_INSTANCE = env->NewGlobalRef(env->GetStaticObjectField(mpv_MPVNode_None, none_field));

    mpv_MPVNode_BooleanNode = FIND_CLASS("is/xyz/mpv/MPVNode$BooleanNode");
    mpv_MPVNode_BooleanNode_init = env->GetMethodID(mpv_MPVNode_BooleanNode, "<init>", "(Z)V");
    mpv_MPVNode_BooleanNode_value = env->GetFieldID(mpv_MPVNode_BooleanNode, "value", "Z");

    mpv_MPVNode_IntNode = FIND_CLASS("is/xyz/mpv/MPVNode$IntNode");
    mpv_MPVNode_IntNode_init = env->GetMethodID(mpv_MPVNode_IntNode, "<init>", "(J)V");
    mpv_MPVNode_IntNode_value = env->GetFieldID(mpv_MPVNode_IntNode, "value", "J");

    mpv_MPVNode_DoubleNode = FIND_CLASS("is/xyz/mpv/MPVNode$DoubleNode");
    mpv_MPVNode_DoubleNode_init = env->GetMethodID(mpv_MPVNode_DoubleNode, "<init>", "(D)V");
    mpv_MPVNode_DoubleNode_value = env->GetFieldID(mpv_MPVNode_DoubleNode, "value", "D");

    mpv_MPVNode_StringNode = FIND_CLASS("is/xyz/mpv/MPVNode$StringNode");
    mpv_MPVNode_StringNode_init = env->GetMethodID(mpv_MPVNode_StringNode, "<init>", "(Ljava/lang/String;)V");
    mpv_MPVNode_StringNode_value = env->GetFieldID(mpv_MPVNode_StringNode, "value", "Ljava/lang/String;");

    mpv_MPVNode_ByteArrayNode = FIND_CLASS("is/xyz/mpv/MPVNode$ByteArrayNode");
    mpv_MPVNode_ByteArrayNode_init = env->GetMethodID(mpv_MPVNode_ByteArrayNode, "<init>", "([B)V");
    mpv_MPVNode_ByteArrayNode_value = env->GetFieldID(mpv_MPVNode_ByteArrayNode, "value", "[B");

    mpv_MPVNode_ArrayNode = FIND_CLASS("is/xyz/mpv/MPVNode$ArrayNode");
    mpv_MPVNode_ArrayNode_init = env->GetMethodID(mpv_MPVNode_ArrayNode, "<init>", "([Lis/xyz/mpv/MPVNode;)V");
    mpv_MPVNode_ArrayNode_value = env->GetFieldID(mpv_MPVNode_ArrayNode, "value", "[Lis/xyz/mpv/MPVNode;");

    mpv_MPVNode_MapNode = FIND_CLASS("is/xyz/mpv/MPVNode$MapNode");
    mpv_MPVNode_MapNode_init = env->GetMethodID(mpv_MPVNode_MapNode, "<init>", "(Ljava/util/Map;)V");
    mpv_MPVNode_MapNode_value = env->GetFieldID(mpv_MPVNode_MapNode, "value", "Ljava/util/Map;");

    #undef FIND_CLASS
    initialized = true;
}
