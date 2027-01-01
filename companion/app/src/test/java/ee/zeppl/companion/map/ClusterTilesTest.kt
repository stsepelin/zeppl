package ee.zeppl.companion.map

import org.junit.Assert.assertEquals
import org.junit.Assert.assertThrows
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.ByteArrayOutputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder

class ClusterTilesTest {

    // --- a minimal vector tile writer -------------------------------------

    private fun varint(v: Int) = ByteArrayOutputStream().also { o ->
        var x = v
        while (x ushr 7 != 0) { o.write(x and 0x7F or 0x80); x = x ushr 7 }
        o.write(x)
    }.toByteArray()

    private fun field(n: Int, body: ByteArray) = varint(n shl 3 or 2) + varint(body.size) + body
    private fun field(n: Int, v: Int) = varint(n shl 3) + varint(v)
    private fun packed(v: List<Int>) = v.fold(ByteArray(0)) { a, x -> a + varint(x) }
    private fun zigzag(v: Int) = (v shl 1) xor (v shr 31)

    /** Paths as x, y pairs in a 4096 grid. */
    private fun feature(type: Int, paths: List<List<Int>>): ByteArray {
        val g = ArrayList<Int>()
        var x = 0
        var y = 0
        for (p in paths) {
            for (i in p.indices step 2) {
                if (i == 0) g += 1 shl 3 or 1
                if (i == 2) g += (p.size / 2 - 1) shl 3 or 2
                g += zigzag(p[i] - x); g += zigzag(p[i + 1] - y)
                x = p[i]; y = p[i + 1]
            }
            if (type == 3) g += 1 shl 3 or 7
        }
        return field(2, packed(listOf(0, 0))) + field(3, type) + field(4, packed(g))
    }

    private fun layer(name: String, cls: String, vararg features: ByteArray): ByteArray = field(
        3,
        field(1, name.toByteArray()) + features.fold(ByteArray(0)) { a, f -> a + field(2, f) } +
            field(3, "class".toByteArray()) + field(4, field(1, cls.toByteArray())) +
            field(5, 4096) + field(15, 2),
    )

    private class Shape(val type: Int, val style: Int, val points: List<Pair<Int, Int>>)

    private fun read(tile: ByteArray): Triple<Int, Int, List<Shape>> {
        val b = ByteBuffer.wrap(tile).order(ByteOrder.LITTLE_ENDIAN)
        assertEquals("ZMT0", String(ByteArray(4).also(b::get)))
        assertEquals(16, b.short.toInt())
        val x = b.int
        val y = b.int
        val shapes = List(b.short.toInt()) {
            Shape(b.get().toInt(), b.get().toInt(), List(b.short.toInt()) { b.short.toInt() to b.short.toInt() })
        }
        assertEquals(0, b.remaining())
        return Triple(x, y, shapes)
    }

    // --- tests ------------------------------------------------------------

    @Test fun `a road is cut at the tile edges`() {
        // West to east along y = 512, the middle of the top row.
        val road = layer("transportation", "primary", feature(2, listOf(listOf(-64, 512, 4160, 512))))
        val tiles = ClusterTiles.cut(road, 100, 200).map(::read)
        assertEquals(16, tiles.size)
        tiles.forEachIndexed { i, (x, y, shapes) ->
            assertEquals(400 + i % 4, x)
            assertEquals(800 + i / 4, y)
            assertEquals(if (i < 4) 1 else 0, shapes.size)
        }
        val s = tiles[1].third.single()
        assertEquals(0, s.type)
        assertEquals(2, s.style)
        assertEquals(listOf(-128 to 2048, 4224 to 2048), s.points)
    }

    @Test fun `a road along a border reaches into the tile next door`() {
        val road = layer("transportation", "primary", feature(2, listOf(listOf(100, 1020, 900, 1020))))
        val tiles = ClusterTiles.cut(road, 0, 0).map { read(it).third }
        assertEquals(listOf(400 to 4080, 3600 to 4080), tiles[0].single().points)
        assertEquals(listOf(400 to -16, 3600 to -16), tiles[4].single().points)
    }

    @Test fun `woods and buildings are kept, sheds and farmland are not`() {
        val house = feature(3, listOf(listOf(100, 100, 150, 100, 150, 150, 100, 150)))
        val shed = feature(3, listOf(listOf(200, 200, 210, 200, 210, 210, 200, 210)))
        val source = layer("building", "x", house, shed) + layer("landcover", "wood", house) +
            layer("landcover", "farmland", house)
        assertEquals(listOf(11, 12), read(ClusterTiles.cut(source, 0, 0)[0]).third.map { it.style })
    }

    @Test fun `a road that leaves and returns becomes two lines`() {
        val road = layer(
            "transportation", "minor",
            feature(2, listOf(listOf(100, 900, 100, 1300, 300, 1300, 300, 900))),
        )
        assertEquals(2, read(ClusterTiles.cut(road, 0, 0)[0]).third.size)
    }

    @Test fun `unwanted ways and layers are left out`() {
        val line = feature(2, listOf(listOf(0, 0, 900, 900)))
        val source = layer("transportation", "path", line) + layer("transportation", "rail", line) +
            layer("poi", "x", feature(3, listOf(listOf(0, 0, 900, 0, 900, 900))))
        assertTrue(ClusterTiles.cut(source, 0, 0).all { read(it).third.isEmpty() })
    }

    @Test fun `an island stays dry`() {
        val lake = listOf(0, 0, 1000, 0, 1000, 1000, 0, 1000)
        val island = listOf(400, 400, 400, 600, 600, 600, 600, 400)
        val water = layer("water", "lake", feature(3, listOf(lake, island)))
        val s = read(ClusterTiles.cut(water, 0, 0)[0]).third.single()
        assertEquals(1, s.type)
        assertEquals(10, s.style)
        fun wet(x: Int, y: Int): Boolean { // even-odd, as the cluster fills
            var inside = false
            s.points.forEachIndexed { i, (xi, yi) ->
                val (xj, yj) = s.points[(i + s.points.size - 1) % s.points.size]
                if ((yi > y) != (yj > y) && x < (xj - xi).toDouble() * (y - yi) / (yj - yi) + xi) inside = !inside
            }
            return inside
        }
        assertTrue(wet(1001, 1003))
        assertTrue(!wet(2001, 2003))
        assertTrue(wet(3001, 2003))
        assertTrue(!wet(4050, 2003))
    }

    @Test fun `a huge tile sheds minor roads to fit`() {
        val scribble = List(6000) { (it * 37) % 1000 }
        val source = layer("transportation", "service", feature(2, listOf(scribble), )) +
            layer("transportation", "service", feature(2, List(6) { scribble })) +
            layer("transportation", "motorway", feature(2, listOf(listOf(0, 0, 900, 900))))
        val tile = ClusterTiles.cut(source, 0, 0)[0]
        assertTrue(tile.size <= MapTileCodec.MAX_TILE_BYTES)
        assertEquals(listOf(3), read(tile).third.map { it.style })
    }

    @Test fun `truncated data is an error, not garbage`() {
        val road = layer("transportation", "primary", feature(2, listOf(listOf(0, 0, 900, 900))))
        assertThrows(IndexOutOfBoundsException::class.java) { ClusterTiles.cut(road.copyOf(road.size - 9), 0, 0) }
    }
}
