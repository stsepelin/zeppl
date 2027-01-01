package ee.zeppl.companion.map

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.ExperimentalCoroutinesApi
import kotlinx.coroutines.Job
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.launch
import java.util.concurrent.atomic.AtomicInteger
import kotlin.math.abs

/**
 * Answers the cluster's tile requests, and fetches the surroundings ahead of time
 * so a gap in phone coverage doesn't become a gap in the map. A newer request
 * replaces one still waiting: the cluster always asks for everything it lacks.
 */
@OptIn(ExperimentalCoroutinesApi::class) // Channel.isEmpty
class MapTileSender(
    private val scope: CoroutineScope,
    private val tiles: MapTileStore,
    private val maxFrame: () -> Int,
    private val send: (List<ByteArray>) -> Unit,
) {
    private class Request(val session: Int, val ids: List<TileId>)

    private val requests = Channel<Request>(Channel.CONFLATED)
    private val session = AtomicInteger()
    private var prefetching: Job? = null
    @Volatile private var around: TileId? = null

    init {
        scope.launch(Dispatchers.IO) {
            tiles.trim()
            for (r in requests) {
                // What is stored must not wait for a download over a poor connection.
                val (stored, missing) = r.ids.filter(::onGrid).partition(tiles::isStored)
                for (id in stored + missing) {
                    if (!requests.isEmpty) break
                    val tile = tiles.tile(id) ?: continue
                    if (r.session == session.get()) send(MapTileCodec.encodeTile(id, tile, maxFrame()))
                }
                r.ids.firstOrNull()?.let { prefetchAround(MapTileStore.parentOf(it)) }
            }
        }
    }

    fun request(ids: List<TileId>) {
        requests.trySend(Request(session.get(), ids))
    }

    /** The link is gone: what it asked for must not reach the next one. */
    fun onLinkDown() {
        session.incrementAndGet()
    }

    private fun onGrid(id: TileId) = id.x in 0 until SIDE && id.y in 0 until SIDE

    private fun prefetchAround(center: TileId) {
        // The nearest missing tile wanders along the edge of what the cluster already
        // has, so start over only once it leaves the square fetched last.
        around?.let { if (abs(center.x - it.x) <= PREFETCH && abs(center.y - it.y) <= PREFETCH) return }
        around = center
        prefetching?.cancel()
        prefetching = scope.launch(Dispatchers.IO) {
            val square = (-PREFETCH..PREFETCH).flatMap { dy -> (-PREFETCH..PREFETCH).map { dx -> dx to dy } }
            for ((dx, dy) in square.sortedBy { (dx, dy) -> dx * dx + dy * dy }) {
                val side = SIDE / ClusterTiles.SPLIT
                val y = center.y + dy
                if (y !in 0 until side) continue
                if (!tiles.prefetch(TileId(Math.floorMod(center.x + dx, side), y))) around = null // try again
            }
        }
    }

    private companion object {
        /** Source tiles each way: about 3 km in Estonia. */
        const val PREFETCH = 2
        const val SIDE = 1 shl MapTileCodec.ZOOM
    }
}
