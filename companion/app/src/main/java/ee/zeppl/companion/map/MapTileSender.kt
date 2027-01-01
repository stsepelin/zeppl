package ee.zeppl.companion.map

import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.channels.Channel
import kotlinx.coroutines.launch
import kotlin.math.abs

/**
 * Answers the cluster's tile requests, and fetches the surroundings ahead of time
 * so a gap in phone coverage doesn't become a gap in the map. A newer request
 * replaces one still waiting: the cluster always asks for everything it lacks.
 */
class MapTileSender(
    private val scope: CoroutineScope,
    private val tiles: MapTileStore,
    private val send: (List<ByteArray>) -> Unit,
) {
    private val requests = Channel<List<TileId>>(Channel.CONFLATED)
    private var prefetching: Job? = null
    private var around: TileId? = null

    init {
        scope.launch(Dispatchers.IO) {
            tiles.trim()
            for (ids in requests) {
                for (id in ids) tiles.tile(id)?.let { send(MapTileCodec.encodeTile(id, it)) }
                ids.firstOrNull()?.let { prefetchAround(MapTileStore.parentOf(it)) }
            }
        }
    }

    fun request(ids: List<TileId>) {
        requests.trySend(ids)
    }

    private fun prefetchAround(center: TileId) {
        // The nearest missing tile wanders along the edge of what the cluster already
        // has, so start over only once it leaves the square fetched last.
        around?.let { if (abs(center.x - it.x) <= PREFETCH && abs(center.y - it.y) <= PREFETCH) return }
        around = center
        prefetching?.cancel()
        prefetching = scope.launch(Dispatchers.IO) {
            val square = (-PREFETCH..PREFETCH).flatMap { dy -> (-PREFETCH..PREFETCH).map { dx -> dx to dy } }
            for ((dx, dy) in square.sortedBy { (dx, dy) -> dx * dx + dy * dy }) {
                tiles.prefetch(TileId(center.x + dx, center.y + dy))
            }
        }
    }

    private companion object {
        /** Source tiles each way: about 3 km in Estonia. */
        const val PREFETCH = 2
    }
}
