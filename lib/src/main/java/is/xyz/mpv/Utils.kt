package `is`.xyz.mpv

import android.annotation.SuppressLint
import android.app.Activity
import android.content.Context
import android.content.res.AssetManager
import android.content.res.Configuration
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Environment
import android.os.Parcelable
import android.os.storage.StorageManager
import android.provider.Settings
import android.util.Log
import android.util.TypedValue
import androidx.core.os.BundleCompat
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.io.IOException
import kotlin.math.abs

object Utils {
    private const val TAG = "mpv"

    data class StoragePath(val path: File, val description: String)

    data class Versions(
        val mpv: String,
        val ffmpeg: String,
        val libPlacebo: String,
    )

    val VERSIONS: Versions by lazy {
        runCatching {
            val raw = MPVLib.getNativeVersions()
            Versions(
                mpv = raw.getOrElse(0) { "unknown" },
                ffmpeg = raw.getOrElse(1) { "unknown" },
                libPlacebo = raw.getOrElse(2) { "unknown" },
            )
        }.getOrElse {
            Versions(mpv = "unavailable", ffmpeg = "unavailable", libPlacebo = "unavailable")
        }
    }

    private fun copyAssetFile(assetManager: AssetManager, filename: String, outFile: File): Boolean {
        return try {
            assetManager.open(filename, AssetManager.ACCESS_STREAMING).use { ins ->
                val avail = ins.available().toLong()
                if (outFile.length() == avail && avail > 0L) {
                    return true
                }
                FileOutputStream(outFile).use { out ->
                    ins.copyTo(out)
                }
            }
            true
        } catch (e: IOException) {
            Log.e(TAG, "Failed to copy asset file: $filename", e)
            false
        }
    }

    private fun writeFontsConf(context: Context, configFile: File) {
        val xml = listOf(
            "<fontconfig>",
            "<dir>/system/fonts/</dir>",
            "<dir>/product/fonts/</dir>",
            "<cachedir>${context.cacheDir.path}</cachedir>",
            "<alias><family>serif</family><prefer><family>Noto Serif</family></prefer></alias>",
            "<alias><family>sans-serif</family><prefer><family>Roboto</family><family>Noto Sans</family></prefer></alias>",
            "<alias><family>monospace</family><prefer><family>Droid Sans Mono</family></prefer></alias>",
            "</fontconfig>",
        ).joinToString("\n")
        try {
            configFile.writeText(xml)
        } catch (e: IOException) {
            Log.w(TAG, "Failed to write fonts.conf", e)
        }
    }

    fun copyAssets(context: Context) {
        val configDir = context.filesDir.path
        copyAssetFile(context.assets, "cacert.pem", File(configDir, "cacert.pem"))
        File(configDir, "subfont.ttf").delete()
        writeFontsConf(context, File(configDir, "fonts.conf"))
    }

    fun findRealPath(fd: Int): String? {
        return try {
            val path = File("/proc/self/fd/$fd").canonicalPath
            if (!path.startsWith("/proc") && File(path).canRead()) {
                FileInputStream(path).use { it.read() }
                path
            } else {
                null
            }
        } catch (_: Exception) {
            null
        }
    }

    fun convertDp(context: Context, dp: Float): Int =
        TypedValue.applyDimension(
            TypedValue.COMPLEX_UNIT_DIP,
            dp,
            context.resources.displayMetrics,
        ).toInt()

    @JvmOverloads
    fun prettyTime(d: Int, sign: Boolean = false): String {
        if (sign) {
            return (if (d >= 0) "+" else "-") + prettyTime(abs(d), false)
        }
        val hours = d / 3600
        val minutes = (d % 3600) / 60
        val seconds = d % 60
        return if (hours == 0) {
            "%02d:%02d".format(minutes, seconds)
        } else {
            "%d:%02d:%02d".format(hours, minutes, seconds)
        }
    }

    fun getScreenBrightness(activity: Activity): Float? {
        val lp = activity.window.attributes
        if (lp.screenBrightness >= 0f) return lp.screenBrightness
        return try {
            Settings.System.getInt(activity.contentResolver, Settings.System.SCREEN_BRIGHTNESS) / 255f
        } catch (_: Settings.SettingNotFoundException) {
            null
        }
    }

    @SuppressLint("NewApi")
    fun getStorageVolumes(context: Context): List<StoragePath> {
        val list = mutableListOf<StoragePath>()
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.N) return list

        val storageManager = context.getSystemService(Context.STORAGE_SERVICE) as StorageManager
        val candidates = mutableListOf<String>()
        context.externalMediaDirs.forEach { if (it != null) candidates.add(it.absolutePath) }
        runCatching {
            File("/proc/mounts").forEachLine { line ->
                val path = line.split(' ').getOrNull(1) ?: return@forEachLine
                if (path.startsWith("/proc") || path.startsWith("/sys") ||
                    path.startsWith("/dev") || path.startsWith("/apex")
                ) return@forEachLine
                candidates.add(path)
            }
        }
        for (candidate in candidates) {
            var root = File(candidate)
            val vol = runCatching { storageManager.getStorageVolume(root) }.getOrNull() ?: continue
            if (vol.state != Environment.MEDIA_MOUNTED && vol.state != Environment.MEDIA_MOUNTED_READ_ONLY) continue
            while (true) {
                val parent = root.parentFile ?: break
                val parentVol = runCatching { storageManager.getStorageVolume(parent) }.getOrNull()
                if (parentVol != vol) break
                root = parent
            }
            if (list.none { it.path == root }) {
                list.add(StoragePath(root, vol.getDescription(context)))
            }
        }
        return list
    }

    fun fileBasename(str: String): String {
        val isUrl = str.contains("://")
        val last = str.replaceBeforeLast('/', "").trimStart('/')
        return if (isUrl) Uri.decode(last.replaceAfter('?', "").trimEnd('?')) else last
    }

    inline fun <reified T : Parcelable> getParcelableArray(bundle: Bundle, key: String): Array<T> {
        val array = BundleCompat.getParcelableArray(bundle, key, T::class.java) ?: return emptyArray()
        return array.mapNotNull { it as? T }.toTypedArray()
    }

    fun isXLargeTablet(context: Context): Boolean =
        context.resources.configuration.screenLayout and Configuration.SCREENLAYOUT_SIZE_MASK >=
            Configuration.SCREENLAYOUT_SIZE_XLARGE

    val MEDIA_EXTENSIONS = setOf(
        "cue", "m3u", "m3u8", "pls", "strm", "vlc",
        "3ga", "3ga2", "a52", "aac", "ac3", "ac4", "adt", "adts", "aif", "aifc", "aiff", "alac",
        "amr", "ape", "au", "awb", "dsf", "dts", "dts-hd", "dtshd", "eac3", "f4a", "flac",
        "lc3", "lpcm", "m1a", "m2a", "m4a", "mka", "mlp", "mp+", "mp1", "mp2", "mp3",
        "mpa", "mpc", "mpga", "mpp", "oga", "ogg", "opus", "pcm", "qoa", "ra", "ram", "rax",
        "shn", "snd", "spx", "tak", "thd", "thd+ac3", "true-hd", "truehd", "tta", "wav", "weba",
        "wma", "wv", "wvp",
        "264", "265", "266", "3g2", "3gp", "3gp2", "3gpp", "3gpp2", "asf", "asx", "av1", "avc",
        "avf", "avi", "divx", "dv", "evo", "evob", "f4v", "flc", "fli", "flic", "flv", "gxf",
        "h264", "h265", "h266", "hdmov", "hdv", "hevc", "lrv", "m1u", "m1v", "m2t", "m2ts",
        "m2v", "m4u", "m4v", "mk3d", "mkv", "mj2", "mov", "mp2v", "mp4", "mp4v", "mpe", "mpeg",
        "mpeg2", "mpeg4", "mpg", "mpg4", "mpl", "mpv", "mpv2", "mts", "mtv", "mxf", "mxu",
        "nsv", "nut", "ogm", "ogv", "ogx", "qt", "qtvr", "rm", "rmvb", "sdp", "tod", "trp",
        "ts", "tsa", "tsv", "tts", "vc1", "vfw", "vob", "vro", "vvc", "webm", "wm", "wmv",
        "wmx", "x264", "x265", "xvid", "y4m", "yuv",
        "apng", "avif", "bmp", "exr", "gif", "heic", "heif", "j2c", "j2k", "jfif", "jp2",
        "jpc", "jpe", "jpeg", "jpg", "jpg2", "png", "qoi", "tga", "tif", "tiff", "webp",
    )

    val PROTOCOLS = setOf(
        "file", "content", "http", "https", "data", "ftp", "archive",
        "rtmp", "rtmps", "rtp", "rtsp", "mms", "mmst", "mmsh", "tcp", "udp", "lavf",
    )
}
