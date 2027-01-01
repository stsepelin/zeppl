package ee.zeppl.companion.map

import android.util.Log
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import org.json.JSONObject
import java.io.DataInputStream
import java.io.DataOutputStream
import java.io.File
import java.io.IOException
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.atomic.AtomicInteger

/**
 * The cluster's map tiles, cut from OpenFreeMap vector tiles and kept on disk so a
 * road ridden once works without a signal. A source tile (about 1.2 km across in
 * Estonia) is fetched and stored as a whole: all 16 cluster tiles in one file.
 */
class MapTileStore(
    private val dir: File,
    private val fetch: (String) -> ByteArray = Http::get,
    private val now: () -> Long = System::currentTimeMillis,
) {
    private val locks = Array(16) { Mutex() }
    private val recent = object : LinkedHashMap<TileId, List<ByteArray>>(32, 0.75f, true) {
        override fun removeEldestEntry(eldest: Map.Entry<TileId, List<ByteArray>>) = size > 32
    }

    @Volatile private var template: String? = null
    @Volatile private var offlineUntil = 0L
    private val failedUntil = ConcurrentHashMap<TileId, Long>()
    private val downloads = AtomicInteger()

    /** One cluster tile, or null if it is neither stored nor reachable. */
    suspend fun tile(id: TileId): ByteArray? {
        val group = group(parentOf(id)) ?: return null
        return group[id.y % ClusterTiles.SPLIT * ClusterTiles.SPLIT + id.x % ClusterTiles.SPLIT]
    }

    /** Whether [tile] can answer without the network. */
    fun isStored(id: TileId): Boolean {
        val parent = parentOf(id)
        return synchronized(recent) { parent in recent } || isFresh(file(parent))
    }

    /** Make sure a source tile is stored. False if it couldn't be fetched. */
    suspend fun prefetch(parent: TileId): Boolean = isFresh(file(parent)) || group(parent) != null

    private fun file(parent: TileId) = File(dir, "${parent.x}_${parent.y}")

    private fun isFresh(file: File) = now() - file.lastModified() < MAX_AGE_MS

    /** Drop the oldest files once the store outgrows [MAX_DISK_BYTES]. */
    fun trim() {
        val files = dir.listFiles()?.sortedBy { it.lastModified() } ?: return
        var total = files.sumOf { it.length() }
        for (f in files) {
            if (total <= MAX_DISK_BYTES) return
            total -= f.length()
            f.delete()
        }
    }

    private suspend fun group(parent: TileId): List<ByteArray>? =
        locks[Math.floorMod(parent.hashCode(), locks.size)].withLock {
            synchronized(recent) { recent[parent] }?.let { return it }
            val file = file(parent)
            val stored = read(file)
            val current = if (stored != null && isFresh(file)) stored else download(parent)?.also { write(file, it) }
            if (current != null) synchronized(recent) { recent[parent] = current }
            current ?: stored
        }

    private fun download(parent: TileId): List<ByteArray>? {
        if (now() < maxOf(offlineUntil, failedUntil[parent] ?: 0L)) return null
        return try {
            val t = template ?: JSONObject(String(fetch(INDEX_URL))).getJSONArray("tiles").getString(0)
                .also { template = it }
            val url = t.replace("{z}", "${ClusterTiles.SOURCE_ZOOM}")
                .replace("{x}", "${parent.x}").replace("{y}", "${parent.y}")
            ClusterTiles.cut(fetch(url), parent.x, parent.y).also { failedUntil.remove(parent) }
        } catch (e: Exception) {
            Log.w(TAG, "map tile $parent: $e")
            val unreachable = template == null || (e is IOException && (e as? HttpStatusException)?.code !in 400..428)
            if (unreachable) {
                offlineUntil = now() + RETRY_MS
            } else {
                // Only this tile, or a map version that has been retired: look that up again.
                failedUntil[parent] = now() + FAILED_RETRY_MS
                template = null
            }
            null
        }
    }

    private fun read(file: File): List<ByteArray>? = try {
        if (!file.exists()) null else DataInputStream(file.inputStream().buffered()).use { s ->
            List(ClusterTiles.SPLIT * ClusterTiles.SPLIT) { ByteArray(s.readUnsignedShort()).also(s::readFully) }
        }
    } catch (e: IOException) {
        Log.w(TAG, "unreadable ${file.name}: $e")
        null
    }

    private fun write(file: File, group: List<ByteArray>) {
        try {
            dir.mkdirs()
            val part = File(dir, "${file.name}.part")
            DataOutputStream(part.outputStream().buffered()).use { s ->
                group.forEach { s.writeShort(it.size); s.write(it) }
            }
            if (!part.renameTo(file)) part.delete()
            if (downloads.incrementAndGet() % TRIM_EVERY == 0) trim()
        } catch (e: IOException) {
            Log.w(TAG, "can't store ${file.name}: $e")
        }
    }

    companion object {
        private const val TAG = "MapTileStore"
        private const val INDEX_URL = "https://tiles.openfreemap.org/planet"
        private const val MAX_AGE_MS = 90L * 24 * 3600 * 1000
        private const val MAX_DISK_BYTES = 200L * 1024 * 1024
        private const val RETRY_MS = 5_000L
        private const val FAILED_RETRY_MS = 60_000L
        private const val TRIM_EVERY = 64

        fun parentOf(id: TileId) = TileId(id.x / ClusterTiles.SPLIT, id.y / ClusterTiles.SPLIT)
    }
}
