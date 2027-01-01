package `is`.xyz.mpv

import android.content.Context
import android.graphics.Bitmap
import android.view.Surface
import java.util.concurrent.CopyOnWriteArrayList

@Suppress("unused")
object MPVLib {
    init {
        System.loadLibrary("mpv")
        System.loadLibrary("player")
    }

    external fun create(appctx: Context)
    external fun init()
    external fun destroy()
    external fun attachSurface(surface: Surface)
    external fun detachSurface()

    external fun command(vararg cmd: String)
    external fun commandNode(vararg cmd: String): MPVNode?
    external fun setOptionString(name: String, value: String): Int

    external fun grabThumbnail(dimension: Int): Bitmap?
    external fun grabThumbnailFast(
        path: String,
        position: Double = 10.0,
        dimension: Int = 512,
        useHwDec: Boolean = false,
    ): Bitmap?
    external fun setThumbnailJavaVM(appctx: Context)
    external fun clearThumbnailCache()

    external fun getNativeVersions(): Array<String>

    external fun getPropertyInt(property: String): Int?
    external fun setPropertyInt(property: String, value: Int)
    external fun getPropertyDouble(property: String): Double?
    external fun setPropertyDouble(property: String, value: Double)
    external fun getPropertyBoolean(property: String): Boolean?
    external fun setPropertyBoolean(property: String, value: Boolean)
    external fun getPropertyString(property: String): String?
    external fun setPropertyString(property: String, value: String)
    external fun getPropertyNode(property: String): MPVNode?
    external fun setPropertyNode(property: String, value: MPVNode)

    @JvmStatic
    fun getPropertyFloat(property: String): Float? = getPropertyDouble(property)?.toFloat()

    @JvmStatic
    fun setPropertyFloat(property: String, value: Float) {
        setPropertyDouble(property, value.toDouble())
    }

    @JvmStatic
    fun getPropertyLong(property: String): Long? = getPropertyInt(property)?.toLong()

    @JvmStatic
    fun setPropertyLong(property: String, value: Long) {
        setPropertyInt(property, value.toInt())
    }

    external fun observeProperty(property: String, format: Int)

    private val observers = CopyOnWriteArrayList<EventObserver>()
    private val logObservers = CopyOnWriteArrayList<LogObserver>()

    @JvmStatic
    fun addObserver(o: EventObserver) {
        observers.addIfAbsent(o)
    }

    @JvmStatic
    fun removeObserver(o: EventObserver) {
        observers.remove(o)
    }

    @JvmStatic
    fun eventProperty(property: String) {
        for (o in observers) o.eventProperty(property)
    }

    @JvmStatic
    fun eventProperty(property: String, value: Long) {
        for (o in observers) o.eventProperty(property, value)
    }

    @JvmStatic
    fun eventProperty(property: String, value: Boolean) {
        for (o in observers) o.eventProperty(property, value)
    }

    @JvmStatic
    fun eventProperty(property: String, value: String) {
        for (o in observers) o.eventProperty(property, value)
    }

    @JvmStatic
    fun eventProperty(property: String, value: Double) {
        for (o in observers) o.eventProperty(property, value)
    }

    @JvmStatic
    fun eventProperty(property: String, value: MPVNode) {
        for (o in observers) o.eventProperty(property, value)
    }

    @JvmStatic
    fun event(eventId: Int, data: MPVNode) {
        for (o in observers) o.event(eventId, data)
    }

    @JvmStatic
    fun addLogObserver(o: LogObserver) {
        logObservers.addIfAbsent(o)
    }

    @JvmStatic
    fun removeLogObserver(o: LogObserver) {
        logObservers.remove(o)
    }

    @JvmStatic
    fun logMessage(prefix: String, level: Int, text: String) {
        for (o in logObservers) o.logMessage(prefix, level, text)
    }

    interface EventObserver {
        fun eventProperty(property: String) {}
        fun eventProperty(property: String, value: Long) {}
        fun eventProperty(property: String, value: Boolean) {}
        fun eventProperty(property: String, value: String) {}
        fun eventProperty(property: String, value: Double) {}
        fun eventProperty(property: String, value: MPVNode) {}
        fun event(eventId: Int, data: MPVNode) {}
    }

    interface LogObserver {
        fun logMessage(prefix: String, level: Int, text: String)
    }

    object MpvFormat {
        const val MPV_FORMAT_NONE: Int = 0
        const val MPV_FORMAT_STRING: Int = 1
        const val MPV_FORMAT_OSD_STRING: Int = 2
        const val MPV_FORMAT_FLAG: Int = 3
        const val MPV_FORMAT_INT64: Int = 4
        const val MPV_FORMAT_DOUBLE: Int = 5
        const val MPV_FORMAT_NODE: Int = 6
        const val MPV_FORMAT_NODE_ARRAY: Int = 7
        const val MPV_FORMAT_NODE_MAP: Int = 8
        const val MPV_FORMAT_BYTE_ARRAY: Int = 9
    }

    object MpvEvent {
        const val MPV_EVENT_NONE: Int = 0
        const val MPV_EVENT_SHUTDOWN: Int = 1
        const val MPV_EVENT_LOG_MESSAGE: Int = 2
        const val MPV_EVENT_GET_PROPERTY_REPLY: Int = 3
        const val MPV_EVENT_SET_PROPERTY_REPLY: Int = 4
        const val MPV_EVENT_COMMAND_REPLY: Int = 5
        const val MPV_EVENT_START_FILE: Int = 6
        const val MPV_EVENT_END_FILE: Int = 7
        const val MPV_EVENT_FILE_LOADED: Int = 8
        const val MPV_EVENT_IDLE: Int = 11
        const val MPV_EVENT_TICK: Int = 14
        const val MPV_EVENT_CLIENT_MESSAGE: Int = 16
        const val MPV_EVENT_VIDEO_RECONFIG: Int = 17
        const val MPV_EVENT_AUDIO_RECONFIG: Int = 18
        const val MPV_EVENT_SEEK: Int = 20
        const val MPV_EVENT_PLAYBACK_RESTART: Int = 21
        const val MPV_EVENT_PROPERTY_CHANGE: Int = 22
        const val MPV_EVENT_QUEUE_OVERFLOW: Int = 24
        const val MPV_EVENT_HOOK: Int = 25
    }

    object MpvLogLevel {
        const val MPV_LOG_LEVEL_NONE: Int = 0
        const val MPV_LOG_LEVEL_FATAL: Int = 10
        const val MPV_LOG_LEVEL_ERROR: Int = 20
        const val MPV_LOG_LEVEL_WARN: Int = 30
        const val MPV_LOG_LEVEL_INFO: Int = 40
        const val MPV_LOG_LEVEL_V: Int = 50
        const val MPV_LOG_LEVEL_DEBUG: Int = 60
        const val MPV_LOG_LEVEL_TRACE: Int = 70
    }
}
