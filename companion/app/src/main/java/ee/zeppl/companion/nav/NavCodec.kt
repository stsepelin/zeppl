package ee.zeppl.companion.nav

import ee.zeppl.companion.ble.Protocol
import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.asinh
import kotlin.math.ceil
import kotlin.math.hypot
import kotlin.math.max
import kotlin.math.roundToInt
import kotlin.math.tan

/** A point on the map's grid: tile * 4096 + position in the tile, at zoom 16. */
data class GridPoint(val x: Int, val y: Int)

/** Mirrors `nav_state_t`. */
enum class NavState { OFF, ON, REROUTING, ARRIVED }

/**
 * Navigation messages to the cluster. Mirrors `firmware/main/display/map/nav_msg.h`;
 * `NavCodecTest` and the firmware's host test check the same bytes. Touch one,
 * touch both.
 */
object NavCodec {
    private const val ROUTE: Byte = 0x0C
    private const val GUIDANCE: Byte = 0x0D
    const val MAX_POINTS = 2048
    private const val CHUNK_POINTS = 50 // 212 bytes, within one 247-byte MTU write
    private const val STREET_MAX = 48

    private const val GRID = 65536.0 * 4096.0

    fun toGrid(p: LatLon) = GridPoint(
        ((p.lon + 180) / 360 * GRID).roundToInt(),
        ((1 - asinh(tan(Math.toRadians(p.lat))) / PI) / 2 * GRID).roundToInt(),
    )

    fun encodeRoute(id: Int, points: List<GridPoint>): List<ByteArray> {
        require(points.size <= MAX_POINTS)
        return (points.indices step CHUNK_POINTS).map { offset ->
            val chunk = points.subList(offset, minOf(offset + CHUNK_POINTS, points.size))
            ByteBuffer.allocate(16 + (chunk.size - 1) * 4).order(ByteOrder.LITTLE_ENDIAN).apply {
                put(ROUTE)
                putShort((capacity() - 3).toShort())
                put(id.toByte())
                putShort(points.size.toShort())
                putShort(offset.toShort())
                putInt(chunk[0].x)
                putInt(chunk[0].y)
                chunk.zipWithNext { a, b ->
                    putShort((b.x - a.x).toShort())
                    putShort((b.y - a.y).toShort())
                }
            }.array()
        }
    }

    fun encodeGuidance(
        state: NavState,
        step: Step?,
        routeId: Int,
        passed: Int,
        turnMetres: Int,
        leftMetres: Int,
        leftSeconds: Int,
        etaMinutes: Int,
    ): ByteArray {
        val street = Protocol.truncatedUtf8(step?.street.orEmpty(), STREET_MAX)
        return ByteBuffer.allocate(24 + street.size).order(ByteOrder.LITTLE_ENDIAN).apply {
            put(GUIDANCE)
            putShort((capacity() - 3).toShort())
            put(state.ordinal.toByte())
            put((step?.maneuver ?: Maneuver.STRAIGHT).ordinal.toByte())
            put((step?.exit ?: 0).toByte())
            put(routeId.toByte())
            putShort(passed.toShort())
            putInt(turnMetres)
            putInt(leftMetres)
            putInt(leftSeconds)
            putShort(etaMinutes.toShort())
            put(street.size.toByte())
            put(street)
        }.array()
    }

    /**
     * The route as the cluster draws it: without the points that make no visible
     * difference, and without hops too long for the wire. [metres] is kept alongside.
     */
    class Line(val points: List<GridPoint>, val metres: DoubleArray)

    fun line(route: Route): Line {
        val grid = route.points.map(::toGrid)
        val keep = simplify(grid)
        val points = ArrayList<GridPoint>()
        val metres = ArrayList<Double>()
        for (k in keep) {
            val to = grid[k]
            val from = points.lastOrNull()
            if (from == to) continue
            val hops = from?.let { ceil(max(abs(to.x - it.x), abs(to.y - it.y)) / 32000.0).toInt() } ?: 1
            val start = metres.lastOrNull() ?: 0.0
            for (h in 1..hops) {
                val t = h.toDouble() / hops
                points += if (h == hops) to else GridPoint(
                    from!!.x + ((to.x - from.x) * t).roundToInt(), from.y + ((to.y - from.y) * t).roundToInt(),
                )
                metres += start + (route.metres[k] - start) * t
            }
        }
        return Line(points, metres.toDoubleArray())
    }

    /** Douglas-Peucker, to about 1.5 m in Estonia. Returns the indices kept. */
    private fun simplify(p: List<GridPoint>, tolerance: Double = 20.0): List<Int> {
        val keep = BooleanArray(p.size)
        keep[0] = true
        keep[p.lastIndex] = true
        val todo = ArrayDeque(listOf(0 to p.lastIndex))
        while (todo.isNotEmpty()) {
            val (a, b) = todo.removeLast()
            val dx = (p[b].x - p[a].x).toDouble()
            val dy = (p[b].y - p[a].y).toDouble()
            val length2 = dx * dx + dy * dy
            var worst = tolerance
            var at = -1
            for (i in a + 1 until b) {
                val x = (p[i].x - p[a].x).toDouble()
                val y = (p[i].y - p[a].y).toDouble()
                val t = if (length2 > 0) ((x * dx + y * dy) / length2).coerceIn(0.0, 1.0) else 0.0
                val off = hypot(x - t * dx, y - t * dy)
                if (off > worst) {
                    worst = off
                    at = i
                }
            }
            if (at >= 0) {
                keep[at] = true
                todo += a to at
                todo += at to b
            }
        }
        return p.indices.filter { keep[it] }
    }
}
