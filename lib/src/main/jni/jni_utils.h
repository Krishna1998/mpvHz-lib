#pragma once

#include <jni.h>

#define jni_func_name(name) Java_is_xyz_mpv_MPVLib_##name
#define jni_func(return_type, name, ...) \
    JNIEXPORT return_type JNICALL jni_func_name(name)(JNIEnv *env, jobject obj, ##__VA_ARGS__)

bool acquire_jni_env(JavaVM *vm, JNIEnv **env);
void init_methods_cache(JNIEnv *env);

// Safe UTF-8 -> jstring helper that avoids JNI abort on malformed bytes from media tags/logs
jstring new_safe_utf8_string(JNIEnv *env, const char *str);

#ifndef UTIL_EXTERN
#define UTIL_EXTERN extern
#endif

UTIL_EXTERN jclass java_Integer, java_Double, java_Boolean, java_Long, java_String;
UTIL_EXTERN jmethodID java_Integer_init, java_Double_init, java_Boolean_init, java_Long_init;

UTIL_EXTERN jclass java_HashMap;
UTIL_EXTERN jmethodID java_HashMap_init, java_HashMap_put;

UTIL_EXTERN jclass android_graphics_Bitmap, android_graphics_Bitmap_Config;
UTIL_EXTERN jmethodID android_graphics_Bitmap_createBitmap;
UTIL_EXTERN jfieldID android_graphics_Bitmap_Config_ARGB_8888;

UTIL_EXTERN jclass mpv_MPVLib;
UTIL_EXTERN jmethodID mpv_MPVLib_eventProperty_S,
    mpv_MPVLib_eventProperty_Sb,
    mpv_MPVLib_eventProperty_Sl,
    mpv_MPVLib_eventProperty_Sd,
    mpv_MPVLib_eventProperty_SS,
    mpv_MPVLib_eventProperty_SN,
    mpv_MPVLib_event_IN,
    mpv_MPVLib_logMessage_SiS;

UTIL_EXTERN jclass mpv_MPVNode,
    mpv_MPVNode_None,
    mpv_MPVNode_BooleanNode,
    mpv_MPVNode_IntNode,
    mpv_MPVNode_DoubleNode,
    mpv_MPVNode_StringNode,
    mpv_MPVNode_ByteArrayNode,
    mpv_MPVNode_ArrayNode,
    mpv_MPVNode_MapNode;
UTIL_EXTERN jobject mpv_MPVNode_None_INSTANCE;
UTIL_EXTERN jmethodID mpv_MPVNode_BooleanNode_init,
    mpv_MPVNode_IntNode_init,
    mpv_MPVNode_DoubleNode_init,
    mpv_MPVNode_StringNode_init,
    mpv_MPVNode_ByteArrayNode_init,
    mpv_MPVNode_ArrayNode_init,
    mpv_MPVNode_MapNode_init;
UTIL_EXTERN jfieldID mpv_MPVNode_BooleanNode_value,
    mpv_MPVNode_IntNode_value,
    mpv_MPVNode_DoubleNode_value,
    mpv_MPVNode_StringNode_value,
    mpv_MPVNode_ByteArrayNode_value,
    mpv_MPVNode_ArrayNode_value,
    mpv_MPVNode_MapNode_value;
UTIL_EXTERN jclass java_Map, java_Map_Entry, java_Set, java_Iterator;
UTIL_EXTERN jmethodID java_Map_entrySet, java_Set_iterator, java_Iterator_hasNext,
    java_Iterator_next, java_Map_Entry_getKey, java_Map_Entry_getValue;
