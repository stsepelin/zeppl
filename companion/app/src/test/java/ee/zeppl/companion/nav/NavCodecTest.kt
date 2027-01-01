package ee.zeppl.companion.nav

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import kotlin.math.abs

class NavCodecTest {

    private fun hex(s: String) = s.split(" ").map { it.toInt(16).toByte() }.toByteArray()

    // The same bytes as in firmware/test_apps/host/tests/test_nav_msg.c.
    @Test fun `guidance matches the firmware's fixture`() = assertArrayEquals(
        hex("0D 1A 00 01 09 02 07 03 00 F0 00 00 00 70 30 00 00 6A 04 00 00 62 04 05 50 C3 A4 72 6E"),
        NavCodec.encodeGuidance(
            NavState.ON, Step(0, Maneuver.ROUNDABOUT, 2, "Pärn", ""), 7, 3, 240, 12400, 1130, 18 * 60 + 42,
        ),
    )

    @Test fun `a route chunk matches the firmware's fixture`() {
        val x = 152666112
        val y = 78782464
        val first = List(50) { GridPoint(0, 0) }
        val tail = listOf(GridPoint(x, y), GridPoint(x + 10, y - 20), GridPoint(x + 10 - 32768, y - 20 + 32767))
        val chunk = NavCodec.encodeRoute(7, first + tail).last()
        // The fixture says 5 points from 2; here it is 53 from 50.
        assertArrayEquals(
            hex("0C 15 00 07 35 00 32 00 00 80 19 09 00 20 B2 04 0A 00 EC FF 00 80 FF 7F"), chunk,
        )
    }

    @Test fun `a route goes out in chunks that fit one write`() {
        val chunks = NavCodec.encodeRoute(1, List(120) { GridPoint(it, it) })
        assertEquals(3, chunks.size)
        assertTrue(chunks.all { it.size <= 244 })
    }

    @Test fun `the street is cut between letters`() {
        val b = NavCodec.encodeGuidance(NavState.ON, Step(0, Maneuver.LEFT, 0, "õ".repeat(40), ""), 0, 0, 0, 0, 0, 0)
        assertEquals(46, b[23].toInt()) // 47 bytes and the firmware's terminator
        assertEquals("õ".repeat(23), String(b, 24, b.size - 24))
    }

    @Test fun `the line drops points on a straight and splits long hops`() {
        val a = LatLon(59.0, 24.0)
        val b = LatLon(59.05, 24.0)
        val middle = LatLon(59.025, 24.0)
        val line = NavCodec.line(Route(listOf(a, middle, b), emptyList(), DoubleArray(3)))
        assertEquals(NavCodec.toGrid(a), line.points.first())
        assertEquals(NavCodec.toGrid(b), line.points.last())
        assertTrue(line.points.size < 12)
        line.points.zipWithNext { p, q -> assertTrue(abs(q.y - p.y) <= 32767 && abs(q.x - p.x) <= 32767) }
        assertEquals(5560.0, line.metres.last(), 5.0)
        assertTrue(line.metres.toList().zipWithNext().all { (p, q) -> q > p })
    }
}
