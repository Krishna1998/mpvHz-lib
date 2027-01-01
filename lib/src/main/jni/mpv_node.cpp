#include "mpv_node.h"
#include "jni_utils.h"

#include <cstdlib>
#include <cstring>

static char *dup_jstring(JNIEnv *env, jstring str) {
    if (!str) return strdup("");
    const char *chars = env->GetStringUTFChars(str, nullptr);
    char *copy = strdup(chars ? chars : "");
    if (chars) env->ReleaseStringUTFChars(str, chars);
    return copy;
}

jobject mpv_node_to_java(JNIEnv *env, const mpv_node *node) {
    if (!node) return mpv_MPVNode_None_INSTANCE;

    switch (node->format) {
    case MPV_FORMAT_NONE:
        return mpv_MPVNode_None_INSTANCE;
    case MPV_FORMAT_FLAG:
        return env->NewObject(mpv_MPVNode_BooleanNode, mpv_MPVNode_BooleanNode_init,
            static_cast<jboolean>(node->u.flag != 0));
    case MPV_FORMAT_INT64:
        return env->NewObject(mpv_MPVNode_IntNode, mpv_MPVNode_IntNode_init,
            static_cast<jlong>(node->u.int64));
    case MPV_FORMAT_DOUBLE:
        return env->NewObject(mpv_MPVNode_DoubleNode, mpv_MPVNode_DoubleNode_init,
            static_cast<jdouble>(node->u.double_));
    case MPV_FORMAT_STRING: {
        jstring jstr = new_safe_utf8_string(env, node->u.string);
        jobject obj = env->NewObject(mpv_MPVNode_StringNode, mpv_MPVNode_StringNode_init, jstr);
        env->DeleteLocalRef(jstr);
        return obj;
    }
    case MPV_FORMAT_BYTE_ARRAY: {
        if (!node->u.ba || !node->u.ba->data) {
            jbyteArray empty = env->NewByteArray(0);
            jobject obj = env->NewObject(mpv_MPVNode_ByteArrayNode, mpv_MPVNode_ByteArrayNode_init, empty);
            env->DeleteLocalRef(empty);
            return obj;
        }
        auto len = static_cast<jsize>(node->u.ba->size);
        jbyteArray arr = env->NewByteArray(len);
        env->SetByteArrayRegion(arr, 0, len, reinterpret_cast<const jbyte *>(node->u.ba->data));
        jobject obj = env->NewObject(mpv_MPVNode_ByteArrayNode, mpv_MPVNode_ByteArrayNode_init, arr);
        env->DeleteLocalRef(arr);
        return obj;
    }
    case MPV_FORMAT_NODE_ARRAY: {
        int count = node->u.list ? node->u.list->num : 0;
        jobjectArray arr = env->NewObjectArray(count, mpv_MPVNode, mpv_MPVNode_None_INSTANCE);
        for (int i = 0; i < count; ++i) {
            jobject elem = mpv_node_to_java(env, &node->u.list->values[i]);
            env->SetObjectArrayElement(arr, i, elem);
            if (elem && elem != mpv_MPVNode_None_INSTANCE) {
                env->DeleteLocalRef(elem);
            }
        }
        jobject obj = env->NewObject(mpv_MPVNode_ArrayNode, mpv_MPVNode_ArrayNode_init, arr);
        env->DeleteLocalRef(arr);
        return obj;
    }
    case MPV_FORMAT_NODE_MAP: {
        int count = node->u.list ? node->u.list->num : 0;
        jobject map = env->NewObject(java_HashMap, java_HashMap_init, count > 0 ? count : 1);
        for (int i = 0; i < count; ++i) {
            jstring key = new_safe_utf8_string(env, node->u.list->keys[i]);
            jobject val = mpv_node_to_java(env, &node->u.list->values[i]);
            jobject prev = env->CallObjectMethod(map, java_HashMap_put, key, val);
            if (prev) env->DeleteLocalRef(prev);
            env->DeleteLocalRef(key);
            if (val && val != mpv_MPVNode_None_INSTANCE) {
                env->DeleteLocalRef(val);
            }
        }
        jobject obj = env->NewObject(mpv_MPVNode_MapNode, mpv_MPVNode_MapNode_init, map);
        env->DeleteLocalRef(map);
        return obj;
    }
    default:
        return mpv_MPVNode_None_INSTANCE;
    }
}

bool java_to_mpv_node(JNIEnv *env, jobject obj, mpv_node *out) {
    out->format = MPV_FORMAT_NONE;
    if (!obj || env->IsInstanceOf(obj, mpv_MPVNode_None)) {
        return true;
    }
    if (env->IsInstanceOf(obj, mpv_MPVNode_BooleanNode)) {
        out->format = MPV_FORMAT_FLAG;
        out->u.flag = env->GetBooleanField(obj, mpv_MPVNode_BooleanNode_value) == JNI_TRUE ? 1 : 0;
        return true;
    }
    if (env->IsInstanceOf(obj, mpv_MPVNode_IntNode)) {
        out->format = MPV_FORMAT_INT64;
        out->u.int64 = static_cast<int64_t>(env->GetLongField(obj, mpv_MPVNode_IntNode_value));
        return true;
    }
    if (env->IsInstanceOf(obj, mpv_MPVNode_DoubleNode)) {
        out->format = MPV_FORMAT_DOUBLE;
        out->u.double_ = static_cast<double>(env->GetDoubleField(obj, mpv_MPVNode_DoubleNode_value));
        return true;
    }
    if (env->IsInstanceOf(obj, mpv_MPVNode_StringNode)) {
        auto jstr = reinterpret_cast<jstring>(env->GetObjectField(obj, mpv_MPVNode_StringNode_value));
        out->format = MPV_FORMAT_STRING;
        out->u.string = dup_jstring(env, jstr);
        if (jstr) env->DeleteLocalRef(jstr);
        return true;
    }
    if (env->IsInstanceOf(obj, mpv_MPVNode_ByteArrayNode)) {
        auto arr = reinterpret_cast<jbyteArray>(env->GetObjectField(obj, mpv_MPVNode_ByteArrayNode_value));
        auto *ba = static_cast<mpv_byte_array *>(calloc(1, sizeof(mpv_byte_array)));
        if (arr) {
            jsize len = env->GetArrayLength(arr);
            ba->size = static_cast<size_t>(len);
            if (len > 0) {
                ba->data = malloc(static_cast<size_t>(len));
                env->GetByteArrayRegion(arr, 0, len, reinterpret_cast<jbyte *>(ba->data));
            }
            env->DeleteLocalRef(arr);
        }
        out->format = MPV_FORMAT_BYTE_ARRAY;
        out->u.ba = ba;
        return true;
    }
    if (env->IsInstanceOf(obj, mpv_MPVNode_ArrayNode)) {
        auto arr = reinterpret_cast<jobjectArray>(env->GetObjectField(obj, mpv_MPVNode_ArrayNode_value));
        auto *list = static_cast<mpv_node_list *>(calloc(1, sizeof(mpv_node_list)));
        if (arr) {
            jsize len = env->GetArrayLength(arr);
            list->num = len;
            if (len > 0) {
                list->values = static_cast<mpv_node *>(calloc(static_cast<size_t>(len), sizeof(mpv_node)));
                for (jsize i = 0; i < len; ++i) {
                    jobject elem = env->GetObjectArrayElement(arr, i);
                    java_to_mpv_node(env, elem, &list->values[i]);
                    if (elem) env->DeleteLocalRef(elem);
                }
            }
            env->DeleteLocalRef(arr);
        }
        out->format = MPV_FORMAT_NODE_ARRAY;
        out->u.list = list;
        return true;
    }
    if (env->IsInstanceOf(obj, mpv_MPVNode_MapNode)) {
        jobject map = env->GetObjectField(obj, mpv_MPVNode_MapNode_value);
        auto *list = static_cast<mpv_node_list *>(calloc(1, sizeof(mpv_node_list)));
        if (map) {
            jobject entries = env->CallObjectMethod(map, java_Map_entrySet);
            jobject iter = env->CallObjectMethod(entries, java_Set_iterator);
            int cap = 8;
            list->keys = static_cast<char **>(calloc(static_cast<size_t>(cap), sizeof(char *)));
            list->values = static_cast<mpv_node *>(calloc(static_cast<size_t>(cap), sizeof(mpv_node)));
            while (env->CallBooleanMethod(iter, java_Iterator_hasNext) == JNI_TRUE) {
                if (list->num >= cap) {
                    cap *= 2;
                    list->keys = static_cast<char **>(realloc(list->keys, static_cast<size_t>(cap) * sizeof(char *)));
                    list->values = static_cast<mpv_node *>(realloc(list->values, static_cast<size_t>(cap) * sizeof(mpv_node)));
                }
                jobject entry = env->CallObjectMethod(iter, java_Iterator_next);
                auto jkey = reinterpret_cast<jstring>(env->CallObjectMethod(entry, java_Map_Entry_getKey));
                jobject jval = env->CallObjectMethod(entry, java_Map_Entry_getValue);
                list->keys[list->num] = dup_jstring(env, jkey);
                java_to_mpv_node(env, jval, &list->values[list->num]);
                list->num++;
                if (jkey) env->DeleteLocalRef(jkey);
                if (jval) env->DeleteLocalRef(jval);
                env->DeleteLocalRef(entry);
            }
            env->DeleteLocalRef(iter);
            env->DeleteLocalRef(entries);
            env->DeleteLocalRef(map);
        }
        out->format = MPV_FORMAT_NODE_MAP;
        out->u.list = list;
        return true;
    }
    return false;
}

void free_custom_mpv_node(mpv_node *node) {
    if (!node) return;
    switch (node->format) {
    case MPV_FORMAT_STRING:
        free(node->u.string);
        break;
    case MPV_FORMAT_BYTE_ARRAY:
        if (node->u.ba) {
            free(node->u.ba->data);
            free(node->u.ba);
        }
        break;
    case MPV_FORMAT_NODE_ARRAY:
        if (node->u.list) {
            for (int i = 0; i < node->u.list->num; ++i) {
                free_custom_mpv_node(&node->u.list->values[i]);
            }
            free(node->u.list->values);
            free(node->u.list);
        }
        break;
    case MPV_FORMAT_NODE_MAP:
        if (node->u.list) {
            for (int i = 0; i < node->u.list->num; ++i) {
                free(node->u.list->keys[i]);
                free_custom_mpv_node(&node->u.list->values[i]);
            }
            free(node->u.list->keys);
            free(node->u.list->values);
            free(node->u.list);
        }
        break;
    default:
        break;
    }
    node->format = MPV_FORMAT_NONE;
}
