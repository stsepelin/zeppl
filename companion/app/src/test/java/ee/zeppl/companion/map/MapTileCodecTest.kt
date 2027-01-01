package ee.zeppl.companion.map

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/** Byte layout shared with the firmware's `test_map_tile_msg.c`. */
class MapTileCodecTest {

    private fun bytes(vararg v: Int) = ByteArray(v.size) { v[it].toByte() }

    @Test fun `second chunk matches the C fixture`() {
        val tile = ByteArray(260).also { it[200] = 7; it[201] = 8 }
        val chunks = MapTileCodec.encodeTile(TileId(37268, 19234), tile)
        assertEquals(2, chunks.size)
        assertTrue(chunks.all { it.size <= 244 })
        val head = bytes(0x0B, 13 + 60, 0, 16, 0x94, 0x91, 0, 0, 0x22, 0x4B, 0, 0, 4, 1, 200, 0, 7, 8)
        assertArrayEquals(head, chunks[1].copyOf(head.size))
        assertEquals(16 + 60, chunks[1].size)
    }

    @Test fun `request matches the C fixture`() {
        val frame = bytes(0x43, 18, 0, 16, 2, 0x94, 0x91, 0, 0, 0x22, 0x4B, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0)
        assertEquals(listOf(TileId(37268, 19234), TileId(1, 2)), MapTileCodec.decodeRequest(frame))
    }

    @Test fun `malformed requests are rejected`() {
        assertNull(MapTileCodec.decodeRequest(bytes(0x43, 2)))
        assertNull(MapTileCodec.decodeRequest(bytes(0x42, 2, 0, 16, 0)))
        assertNull(MapTileCodec.decodeRequest(bytes(0x43, 2, 0, 15, 0)))
        assertNull(MapTileCodec.decodeRequest(bytes(0x43, 2, 0, 16, 1)))
        assertNull(MapTileCodec.decodeRequest(bytes(0x43, 9, 0, 16, 0)))
    }

    @Test fun `chunks shrink to fit a smaller MTU`() {
        val tile = ByteArray(1000) { it.toByte() }
        val chunks = MapTileCodec.encodeTile(TileId(1, 2), tile, maxFrame = 182)
        assertEquals(182, chunks.maxOf { it.size })
        assertEquals(tile.toList(), chunks.flatMap { it.drop(16) })
    }
}
