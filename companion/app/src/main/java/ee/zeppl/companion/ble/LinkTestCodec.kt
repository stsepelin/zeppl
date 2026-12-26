package ee.zeppl.companion.ble

import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * Phone -> cluster throughput test. Mirrors
 * `firmware/main/connectivity/phone/link_test.h`; `LinkTestCodecTest` checks the
 * bytes the firmware's host test produces. Touch one, touch both.
 */
object LinkTestCodec {
    const val TYPE: Byte = 0x0A
    const val RESULT_TYPE: Byte = 0x42

    private const val OP_START: Byte = 1
    private const val OP_DATA: Byte = 2
    private const val OP_END: Byte = 3
    private const val RESULT_PAYLOAD = 10

    /** Same chunk as [IconSender], the size a streamed map tile would use. */
    const val CHUNK = 200
    const val PACKETS = 240

    data class Result(val packets: Int, val bytes: Long, val elapsedMs: Long) {
        val lost: Int get() = PACKETS - packets
        val bytesPerSecond: Long? get() = if (elapsedMs > 0) bytes * 1000 / elapsedMs else null
    }

    fun start(): ByteArray = frame(OP_START, 0)
    fun data(): ByteArray = frame(OP_DATA, CHUNK)
    fun end(): ByteArray = frame(OP_END, 0)

    private fun frame(op: Byte, filler: Int): ByteArray {
        val buf = ByteBuffer.allocate(4 + filler).order(ByteOrder.LITTLE_ENDIAN)
        buf.put(TYPE)
        buf.putShort((1 + filler).toShort())
        buf.put(op)
        return buf.array()
    }

    /** Decode a 0x42 frame; null if it isn't a well-formed result. */
    fun decode(bytes: ByteArray): Result? {
        if (bytes.size < 3 + RESULT_PAYLOAD || bytes[0] != RESULT_TYPE) return null
        val b = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN)
        if (b.getShort(1).toInt() != RESULT_PAYLOAD) return null
        return Result(
            packets = b.getShort(3).toInt() and 0xFFFF,
            bytes = b.getInt(5).toLong() and 0xFFFFFFFFL,
            elapsedMs = b.getInt(9).toLong() and 0xFFFFFFFFL,
        )
    }
}
