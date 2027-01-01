package ee.zeppl.companion.map

/** One ring or line of a feature, as x0, y0, x1, y1, ... in layer units. */
typealias Path = IntArray

class VectorFeature(
    val layer: String,
    val extent: Int,
    val isPolygon: Boolean,
    val paths: List<Path>,
    val tags: Map<String, String>,
)

/**
 * Reads the parts of a Mapbox Vector Tile the cluster's map needs: lines and
 * polygons with their string tags, from the layers asked for.
 * Format: https://github.com/mapbox/vector-tile-spec/tree/master/2.1
 */
object VectorTile {

    fun parse(bytes: ByteArray, layers: Set<String>): List<VectorFeature> {
        val out = ArrayList<VectorFeature>()
        val r = Reader(bytes, 0, bytes.size)
        while (r.hasMore()) {
            if (r.nextField() == 3) readLayer(r.message(), layers, out) else r.skip()
        }
        return out
    }

    private fun readLayer(r: Reader, layers: Set<String>, out: MutableList<VectorFeature>) {
        var name = ""
        var extent = 4096
        val keys = ArrayList<String>()
        val values = ArrayList<String?>()
        val features = ArrayList<Reader>()
        while (r.hasMore()) {
            when (r.nextField()) {
                1 -> name = r.string()
                2 -> features += r.message()
                3 -> keys += r.string()
                4 -> values += readString(r.message())
                5 -> extent = r.varint().toInt()
                else -> r.skip()
            }
        }
        if (name in layers) features.forEach { readFeature(it, name, extent, keys, values)?.let(out::add) }
    }

    private fun readString(r: Reader): String? {
        var s: String? = null
        while (r.hasMore()) if (r.nextField() == 1) s = r.string() else r.skip()
        return s
    }

    private fun readFeature(
        r: Reader, layer: String, extent: Int, keys: List<String>, values: List<String?>,
    ): VectorFeature? {
        var type = 0
        var tags = IntArray(0)
        var geometry = IntArray(0)
        while (r.hasMore()) {
            when (r.nextField()) {
                2 -> tags = r.packed()
                3 -> type = r.varint().toInt()
                4 -> geometry = r.packed()
                else -> r.skip()
            }
        }
        if (type != LINE && type != POLYGON) return null
        val named = HashMap<String, String>()
        for (i in 0 until tags.size - 1 step 2) {
            values.getOrNull(tags[i + 1])?.let { v -> keys.getOrNull(tags[i])?.let { named[it] = v } }
        }
        return VectorFeature(layer, extent, type == POLYGON, decodeGeometry(geometry), named)
    }

    private fun decodeGeometry(g: IntArray): List<Path> {
        val paths = ArrayList<Path>()
        var path = ArrayList<Int>()
        var x = 0
        var y = 0
        var i = 0
        fun flush() {
            if (path.size >= 4) paths += path.toIntArray()
            path = ArrayList()
        }
        while (i < g.size) {
            val command = g[i] and 7
            val count = g[i] ushr 3
            i++
            if (command == CLOSE_PATH) continue
            require(command == MOVE_TO || command == LINE_TO) { "bad geometry command $command" }
            repeat(count) {
                if (command == MOVE_TO) flush()
                x += unzigzag(g[i++])
                y += unzigzag(g[i++])
                path += x
                path += y
            }
        }
        flush()
        return paths
    }

    private fun unzigzag(v: Int) = (v ushr 1) xor -(v and 1)

    private const val LINE = 2
    private const val POLYGON = 3
    private const val MOVE_TO = 1
    private const val LINE_TO = 2
    private const val CLOSE_PATH = 7

    /** Just enough protobuf. Running off the end throws IndexOutOfBoundsException. */
    private class Reader(private val b: ByteArray, private var pos: Int, private val end: Int) {
        private var wire = 0

        fun hasMore() = pos < end

        fun nextField(): Int {
            val tag = varint().toInt()
            wire = tag and 7
            return tag ushr 3
        }

        fun varint(): Long {
            var v = 0L
            var shift = 0
            while (true) {
                val c = b[pos++].toInt()
                v = v or ((c and 0x7F).toLong() shl shift)
                if (c >= 0) return v
                shift += 7
                require(shift < 64) { "varint too long" }
            }
        }

        fun message(): Reader {
            val n = varint().toInt()
            if (n < 0 || n > end - pos) throw IndexOutOfBoundsException("length $n at $pos")
            return Reader(b, pos, pos + n).also { pos += n }
        }

        fun string(): String = message().let { String(it.b, it.pos, it.end - it.pos, Charsets.UTF_8) }

        fun packed(): IntArray {
            val r = message()
            val out = ArrayList<Int>()
            while (r.hasMore()) out += r.varint().toInt()
            return out.toIntArray()
        }

        fun skip() {
            when (wire) {
                0 -> varint()
                1 -> pos += 8
                2 -> message()
                5 -> pos += 4
                else -> throw IllegalArgumentException("wire type $wire")
            }
        }
    }
}
