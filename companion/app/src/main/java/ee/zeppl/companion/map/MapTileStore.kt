package ee.zeppl.companion.map

import android.util.Log
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import org.json.JSONObject
import java.io.DataInputStream
import java.io.DataOutputStream
import java.io.File
import java.io.IOException
import java.net.HttpURLConnection
import java.net.URL

/**
 * The cluster's map tiles, cut from OpenFreeMap vector tiles and kept on disk so a
 * road ridden once works without a signal. A source tile (about 1.2 km across in
 * Estonia) is fetched and stored as a whole: all 16 cluster tiles in one file.
 */
class MapTileStore(
    private val dir: File,
    private val fetch: (String) -> ByteArray = ::httpGet,
    private val now: () -> Long = System::currentTimeMillis,
) {
    private val locks = Array(16) { Mutex() }
    private val recent = object : LinkedHashMap<TileId, List<ByteArray>>(32, 0.75f, true) {
        override fun removeEldestEntry(eldest: Map.Entry<TileId, List<ByteArray>>) = size > 32
    }

    @Volatile private var template: String? = null
    @Volatile private var offlineUntil = 0L

    /** One cluster tile, or null if it is neither stored nor reachable. */
    suspend fun tile(id: TileId): ByteArray? {
        val group = group(parentOf(id)) ?: return null
        return group[id.y % ClusterTiles.SPLIT * ClusterTiles.SPLIT + id.x % ClusterTiles.SPLIT]
    }

    /** Make sure a source tile is stored. */
    suspend fun prefetch(parent: TileId) {
        group(parent)
    }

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
            val file = File(dir, "${parent.x}_${parent.y}")
            val stored = read(file)
            val fresh = stored != null && now() - file.lastModified() < MAX_AGE_MS
            val group = if (fresh) stored else download(parent)?.also { write(file, it) } ?: stored
            if (group != null) synchronized(recent) { recent[parent] = group }
            group
        }

    private fun download(parent: TileId): List<ByteArray>? {
        if (now() < offlineUntil) return null
        return try {
            val t = template ?: JSONObject(String(fetch(INDEX_URL))).getJSONArray("tiles").getString(0)
                .also { template = it }
            val url = t.replace("{z}", "${ClusterTiles.SOURCE_ZOOM}")
                .replace("{x}", "${parent.x}").replace("{y}", "${parent.y}")
            ClusterTiles.cut(fetch(url), parent.x, parent.y)
        } catch (e: Exception) {
            // No signal, a retired map version, or a tile that doesn't parse. Look the
            // version up again next time, and don't hold up stored tiles meanwhile.
            Log.w(TAG, "map tile $parent: $e")
            template = null
            offlineUntil = now() + RETRY_MS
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

        fun parentOf(id: TileId) = TileId(id.x / ClusterTiles.SPLIT, id.y / ClusterTiles.SPLIT)

        private fun httpGet(url: String): ByteArray {
            val c = URL(url).openConnection() as HttpURLConnection
            try {
                c.connectTimeout = 5_000
                c.readTimeout = 10_000
                // Android's default names the phone model; the tile server has no use for it.
                c.setRequestProperty("User-Agent", "map-tiles/1")
                if (c.responseCode == 204) return ByteArray(0) // nothing there, e.g. open sea
                if (c.responseCode != 200) throw IOException("HTTP ${c.responseCode}")
                return c.inputStream.use { it.readBytes() }
            } finally {
                c.disconnect()
            }
        }
    }
}
