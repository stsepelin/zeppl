package ee.zeppl.companion.ble

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

/** Byte layout shared with the firmware's `test_link_test.c`. */
class LinkTestCodecTest {

    @Test fun `control frames carry only the op`() {
        assertArrayEquals(byteArrayOf(0x0A, 0x01, 0x00, 0x01), LinkTestCodec.start())
        assertArrayEquals(byteArrayOf(0x0A, 0x01, 0x00, 0x03), LinkTestCodec.end())
    }

    @Test fun `data frame fits one 247-byte MTU write`() {
        val f = LinkTestCodec.data()
        assertEquals(4 + LinkTestCodec.CHUNK, f.size)
        assertEquals(1 + LinkTestCodec.CHUNK, f[1].toInt() and 0xFF)
        assertEquals(2, f[3].toInt())
    }

    @Test fun `decode matches the C fixture`() {
        val r = LinkTestCodec.decode(
            byteArrayOf(0x42, 10, 0, 3, 0, 0x90.toByte(), 0x01, 0, 0, 0x2C, 0x01, 0, 0),
        )!!
        assertEquals(3, r.packets)
        assertEquals(400L, r.bytes)
        assertEquals(300L, r.elapsedMs)
        assertEquals(1333L, r.bytesPerSecond)
        assertEquals(LinkTestCodec.PACKETS - 3, r.lost)
    }

    @Test fun `no rate without elapsed time`() {
        assertNull(LinkTestCodec.Result(1, 0, 0).bytesPerSecond)
    }

    @Test fun `malformed results are rejected`() {
        assertNull(LinkTestCodec.decode(byteArrayOf(0x42, 10, 0)))
        assertNull(LinkTestCodec.decode(ByteArray(13)))
        assertNull(LinkTestCodec.decode(ByteArray(13).also { it[0] = 0x42 }))
    }
}
