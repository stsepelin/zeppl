package ee.zeppl.companion.map

import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.roundToInt

/**
 * Cuts one z14 vector tile into the 16 z16 tiles the cluster draws, in its own
 * format (ZMT0, described in `tools/maptiles/bake.py`). Every tile is produced,
 * empty ones too, so the cluster can tell "nothing there" from "not here yet".
 */
object ClusterTiles {
    const val SOURCE_ZOOM = 14
    const val SPLIT = 1 shl (MapTileCodec.ZOOM - SOURCE_ZOOM)
    val LAYERS = setOf("transportation", "water", "waterway", "landcover", "building")

    private const val EXTENT = 4096

    /**
     * How far lines and areas reach past their tile, as a share of it: half the widest
     * road and its soft edge, which would otherwise be cut off along the border.
     */
    private const val MARGIN = 1.0 / 32

    /** Smaller buildings, under about 60 m2 in Estonia, are only noise. */
    private const val MIN_BUILDING = 6e-4
    private const val HEADER = 16

    /** The cluster's polygon fill takes no more points than this. */
    private const val MAX_POLYGON = 1024

    private const val STYLE_MINOR = 0
    private const val STYLE_MID = 1
    private const val STYLE_PRIMARY = 2
    private const val STYLE_MAJOR = 3
    private const val STYLE_WATER = 10
    private const val STYLE_BUILDING = 11
    private const val STYLE_GREEN = 12

    private class Shape(val isPolygon: Boolean, val style: Int, val points: IntArray) {
        val size get() = 4 + points.size * 2
    }

    /** Row by row: index = (y % SPLIT) * SPLIT + (x % SPLIT). */
    fun cut(source: ByteArray, x14: Int, y14: Int): List<ByteArray> {
        val features = VectorTile.parse(source, LAYERS)
        return List(SPLIT * SPLIT) { i ->
            val col = i % SPLIT
            val row = i / SPLIT
            val shapes = features.flatMap { f -> style(f)?.let { clip(f, it, col, row) } ?: emptyList() }
            encode(x14 * SPLIT + col, y14 * SPLIT + row, fit(shapes))
        }
    }

    private fun style(f: VectorFeature): Int? = when (f.layer) {
        "water" -> if (f.isPolygon) STYLE_WATER else null
        "waterway" -> if (f.isPolygon || f.tags["brunnel"] == "tunnel") null else STYLE_WATER
        "building" -> if (f.isPolygon) STYLE_BUILDING else null
        "landcover" -> if (f.isPolygon && f.tags["class"] in setOf("wood", "grass")) STYLE_GREEN else null
        else -> if (f.isPolygon) null else when (f.tags["class"]) {
            "motorway", "trunk" -> STYLE_MAJOR
            "primary" -> STYLE_PRIMARY
            "secondary", "tertiary" -> STYLE_MID
            "minor", "service", "busway" -> STYLE_MINOR
            else -> null // rail, ferries, and ways a motorcycle can't use
        }
    }

    /** Least important first out, so a dense tile loses buildings rather than failing. */
    private fun fit(shapes: List<Shape>): List<Shape> {
        var left = shapes
        for (drop in listOf(STYLE_BUILDING, STYLE_GREEN, STYLE_MINOR, STYLE_WATER, STYLE_MID)) {
            if (HEADER + left.sumOf { it.size } <= MapTileCodec.MAX_TILE_BYTES) return left
            left = left.filter { it.style != drop }
        }
        var room = MapTileCodec.MAX_TILE_BYTES - HEADER
        return left.takeWhile { room -= it.size; room >= 0 }
    }

    private fun encode(x: Int, y: Int, shapes: List<Shape>): ByteArray {
        val b = ByteBuffer.allocate(HEADER + shapes.sumOf { it.size }).order(ByteOrder.LITTLE_ENDIAN)
        b.put("ZMT0".toByteArray(Charsets.US_ASCII))
        b.putShort(MapTileCodec.ZOOM.toShort())
        b.putInt(x)
        b.putInt(y)
        b.putShort(shapes.size.toShort())
        for (s in shapes) {
            b.put(if (s.isPolygon) 1 else 0)
            b.put(s.style.toByte())
            b.putShort((s.points.size / 2).toShort())
            s.points.forEach { b.putShort(it.toShort()) }
        }
        return b.array()
    }

    // --- clipping, in tile-local units of the z16 tile (0..1) -------------

    private fun clip(f: VectorFeature, style: Int, col: Int, row: Int): List<Shape> {
        val scale = SPLIT.toDouble() / f.extent
        val local = f.paths.map { p ->
            DoubleArray(p.size) { i -> p[i] * scale - if (i % 2 == 0) col else row }
        }
        return if (f.isPolygon) clipPolygons(local, style) else local.flatMap { clipLine(it, style) }
    }

    private fun quantise(v: Double) = (v.coerceIn(-MARGIN, 1 + MARGIN) * EXTENT).roundToInt()

    private fun clipLine(p: DoubleArray, style: Int): List<Shape> {
        val out = ArrayList<Shape>()
        var run = ArrayList<Int>()
        fun flush() {
            if (run.size >= 4) out += Shape(false, style, run.toIntArray())
            run = ArrayList()
        }
        fun add(x: Int, y: Int) {
            if (run.size < 2 || run[run.size - 2] != x || run[run.size - 1] != y) {
                run += x
                run += y
            }
        }
        for (i in 0 until p.size - 2 step 2) {
            val s = clipSegment(p[i], p[i + 1], p[i + 2], p[i + 3])
            if (s == null) {
                flush()
                continue
            }
            val x0 = quantise(s[0])
            val y0 = quantise(s[1])
            if (run.isNotEmpty() && (run[run.size - 2] != x0 || run[run.size - 1] != y0)) flush()
            add(x0, y0)
            add(quantise(s[2]), quantise(s[3]))
        }
        flush()
        return out
    }

    /** Liang-Barsky against the tile and its margin; null if the segment misses it. */
    private fun clipSegment(x0: Double, y0: Double, x1: Double, y1: Double): DoubleArray? {
        val dx = x1 - x0
        val dy = y1 - y0
        var t0 = 0.0
        var t1 = 1.0
        val p = doubleArrayOf(-dx, dx, -dy, dy)
        val q = doubleArrayOf(x0 + MARGIN, 1 + MARGIN - x0, y0 + MARGIN, 1 + MARGIN - y0)
        for (i in 0 until 4) {
            if (p[i] == 0.0) {
                if (q[i] < 0) return null
                continue
            }
            val t = q[i] / p[i]
            if (p[i] < 0) t0 = maxOf(t0, t) else t1 = minOf(t1, t)
            if (t0 > t1) return null
        }
        return doubleArrayOf(x0 + t0 * dx, y0 + t0 * dy, x0 + t1 * dx, y0 + t1 * dy)
    }

    /**
     * Rings come as an outer one followed by its holes (islands), told apart by
     * winding. The cluster fills single even-odd rings, so each hole is stitched to
     * its outer ring by a bridge walked both ways, which cancels out.
     */
    private fun clipPolygons(rings: List<DoubleArray>, style: Int): List<Shape> {
        val out = ArrayList<Shape>()
        var current = ArrayList<Int>()
        fun flush() {
            if (current.size >= 6) out += Shape(true, style, current.toIntArray())
            current = ArrayList()
        }
        var outerVisible = false
        for (ring in rings) {
            val outer = signedArea(ring) > 0
            if (outer) flush()
            if (style == STYLE_BUILDING && (!outer || signedArea(ring) / 2 < MIN_BUILDING)) continue
            val clipped = clipRing(ring)
            if (outer) outerVisible = clipped != null
            if (clipped == null || !outerVisible) continue
            if (outer) {
                current.addAll(clipped)
            } else if ((current.size + clipped.size) / 2 + 3 <= MAX_POLYGON) {
                val x = current[0]
                val y = current[1]
                current.add(x)
                current.add(y)
                current.addAll(clipped)
                current.add(clipped[0])
                current.add(clipped[1])
            }
        }
        flush()
        return out
    }

    private fun signedArea(r: DoubleArray): Double {
        var a = 0.0
        var j = r.size - 2
        for (i in r.indices step 2) {
            a += r[j] * r[i + 1] - r[i] * r[j + 1]
            j = i
        }
        return a
    }

    /** Sutherland-Hodgman against the tile and its margin, quantised; null if nothing is left. */
    private fun clipRing(ring: DoubleArray): List<Int>? {
        var p = ring
        for (edge in 0 until 4) {
            p = clipEdge(p, axis = edge / 2, bound = if (edge % 2 == 0) -MARGIN else 1 + MARGIN, keepAbove = edge % 2 == 0)
            if (p.isEmpty()) return null
        }
        val out = ArrayList<Int>()
        for (i in p.indices step 2) {
            val x = quantise(p[i])
            val y = quantise(p[i + 1])
            if (out.size < 2 || out[out.size - 2] != x || out[out.size - 1] != y) {
                out += x
                out += y
            }
        }
        return if (out.size >= 6) thin(out) else null
    }

    private fun clipEdge(p: DoubleArray, axis: Int, bound: Double, keepAbove: Boolean): DoubleArray {
        val out = ArrayList<Double>()
        fun inside(i: Int) = if (keepAbove) p[i + axis] >= bound else p[i + axis] <= bound
        var prev = p.size - 2
        for (cur in p.indices step 2) {
            if (inside(cur) != inside(prev)) {
                val t = (bound - p[prev + axis]) / (p[cur + axis] - p[prev + axis])
                out += p[prev] + t * (p[cur] - p[prev])
                out += p[prev + 1] + t * (p[cur + 1] - p[prev + 1])
            }
            if (inside(cur)) {
                out += p[cur]
                out += p[cur + 1]
            }
            prev = cur
        }
        return out.toDoubleArray()
    }

    /** Keep a very detailed shoreline inside the cluster's point limit. */
    private fun thin(points: List<Int>): List<Int> {
        val n = points.size / 2
        val step = (n + MAX_POLYGON - 1) / MAX_POLYGON
        if (step <= 1) return points
        return (0 until n step step).flatMap { listOf(points[it * 2], points[it * 2 + 1]) }
    }
}
