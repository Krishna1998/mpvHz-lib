#pragma once

#include <jni.h>
#include <mpv/client.h>

jobject mpv_node_to_java(JNIEnv *env, const mpv_node *node);
bool java_to_mpv_node(JNIEnv *env, jobject obj, mpv_node *out);
void free_custom_mpv_node(mpv_node *node);
