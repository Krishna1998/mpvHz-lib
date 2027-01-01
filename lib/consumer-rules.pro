# Keep is.xyz.mpv JNI callbacks and node classes intact under R8/ProGuard
-keep class is.xyz.mpv.MPVLib { *; }
-keep class is.xyz.mpv.MPVLib$* { *; }
-keep class is.xyz.mpv.MPVNode { *; }
-keep class is.xyz.mpv.MPVNode$* { *; }
-keep class is.xyz.mpv.FastThumbnails { *; }
-keep class is.xyz.mpv.Utils { *; }
-keep class is.xyz.mpv.Utils$* { *; }
-keep class is.xyz.mpv.KeyMappingKt { *; }
