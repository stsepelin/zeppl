package ee.zeppl.companion.map

import java.nio.ByteBuffer
import java.nio.ByteOrder

data class TileId(val x: Int, val y: Int)

/**
 * Map tiles over the cluster link. Mirrors
 * `firmware/main/display/map/map_tile_msg.h`; `MapTileCodecTest` and the
 * firmware's host test check the same bytes. Touch one, touch both.
 */
object MapTileCodec {
    const val REQUEST_TYPE: Byte = 0x43
    const val CHUNK_TYPE: Byte = 0x0B
    const val ZOOM = 16
    const val MAX_TILE_BYTES = 32768

    /** With the 16-byte header this fits one 247-byte MTU write. */
    const val CHUNK = 200
    private const val HEADER = 16

    /** Tiles the cluster asks for, nearest first; null if it isn't a well-formed request. */
    fun decodeRequest(bytes: ByteArray): List<TileId>? {
        if (bytes.size < 5 || bytes[0] != REQUEST_TYPE) return null
        val b = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN)
        val n = bytes[4].toInt() and 0xFF
        if (b.getShort(1).toInt() != bytes.size - 3 || bytes[3].toInt() != ZOOM) return null
        if (bytes.size != 5 + n * 8) return null
        return List(n) { TileId(b.getInt(5 + it * 8), b.getInt(9 + it * 8)) }
    }

    /** `maxFrame`: the longest write the link takes, for one that settled on a smaller MTU. */
    fun encodeTile(id: TileId, tile: ByteArray, maxFrame: Int = HEADER + CHUNK): List<ByteArray> {
        require(tile.size in 1..MAX_TILE_BYTES)
        val chunk = (maxFrame - HEADER).coerceIn(1, CHUNK)
        return (tile.indices step chunk).map { offset ->
            val len = minOf(chunk, tile.size - offset)
            ByteBuffer.allocate(HEADER + len).order(ByteOrder.LITTLE_ENDIAN).apply {
                put(CHUNK_TYPE)
                putShort((HEADER - 3 + len).toShort())
                put(ZOOM.toByte())
                putInt(id.x)
                putInt(id.y)
                putShort(tile.size.toShort())
                putShort(offset.toShort())
                put(tile, offset, len)
            }.array()
        }
    }
}
