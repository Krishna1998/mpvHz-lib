package `is`.xyz.mpv

import android.content.Context
import android.graphics.Bitmap
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.async
import kotlinx.coroutines.awaitAll
import kotlinx.coroutines.coroutineScope
import kotlinx.coroutines.sync.Semaphore
import kotlinx.coroutines.sync.withPermit
import kotlinx.coroutines.withContext
import java.util.concurrent.atomic.AtomicBoolean

object FastThumbnails {
    private const val MAX_PARALLEL_THUMBNAILS = 3
    private val initialized = AtomicBoolean(false)
    private val semaphore = Semaphore(MAX_PARALLEL_THUMBNAILS)

    @JvmStatic
    fun initialize(context: Context) {
        if (initialized.compareAndSet(false, true)) {
            MPVLib.setThumbnailJavaVM(context.applicationContext)
        }
    }

    @JvmStatic
    fun isInitialized(): Boolean = initialized.get()

    @JvmStatic
    fun clearCache() {
        MPVLib.clearThumbnailCache()
    }

    @JvmStatic
    @JvmOverloads
    fun generate(
        path: String,
        position: Double = 10.0,
        dimension: Int = 512,
        useHwDec: Boolean = false,
    ): Bitmap? = MPVLib.grabThumbnailFast(path, position, dimension, useHwDec)

    suspend fun generateAsync(
        path: String,
        position: Double = 10.0,
        dimension: Int = 512,
        useHwDec: Boolean = false,
    ): Bitmap? = withContext(Dispatchers.IO) {
        semaphore.withPermit {
            generate(path, position, dimension, useHwDec)
        }
    }

    @JvmStatic
    @JvmOverloads
    fun generateMultiple(
        path: String,
        positions: List<Double>,
        dimension: Int = 512,
        useHwDec: Boolean = false,
    ): List<Bitmap?> = positions.map { pos ->
        generate(path, pos, dimension, useHwDec)
    }

    suspend fun generateMultipleAsync(
        path: String,
        positions: List<Double>,
        dimension: Int = 512,
        useHwDec: Boolean = false,
    ): List<Bitmap?> = coroutineScope {
        positions.map { pos ->
            async(Dispatchers.IO) {
                semaphore.withPermit {
                    generate(path, pos, dimension, useHwDec)
                }
            }
        }.awaitAll()
    }

    @JvmStatic
    @JvmOverloads
    fun benchmark(
        path: String,
        position: Double = 10.0,
        dimension: Int = 512,
        useHwDec: Boolean = false,
    ): Pair<Bitmap?, Long> {
        val start = System.nanoTime()
        val bmp = generate(path, position, dimension, useHwDec)
        val elapsedMs = (System.nanoTime() - start) / 1_000_000L
        return bmp to elapsedMs
    }
}
