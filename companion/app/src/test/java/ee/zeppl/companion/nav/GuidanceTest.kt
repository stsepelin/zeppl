package ee.zeppl.companion.nav

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import java.util.Locale

class GuidanceTest {
    private val route = cornerRoute()

    private fun progress(along: Double): Progress {
        val step = route.steps.first { route.metres[it.at] > along }
        return Progress(
            route.points[0], 0.0, along, step, route.metres[step.at] - along, route.length - along, 0.0,
            onRoute = true, offRoute = false, arrived = false,
        )
    }

    @Test fun `each turn is said ahead and at the turn, once each`() {
        val a = Announcer(Locale.ENGLISH)
        assertNull(a.update(progress(100.0), 14.0))
        assertEquals("In 300 meters. Turn right onto Main.", a.update(progress(660.0), 14.0))
        assertNull(a.update(progress(700.0), 14.0))
        assertEquals("Turn right onto Main.", a.update(progress(930.0), 14.0))
        assertNull(a.update(progress(960.0), 14.0))
        assertNull(a.update(progress(1010.0), 14.0))
        assertEquals("In 300 meters. You have arrived.", a.update(progress(1680.0), 14.0))
    }

    @Test fun `distances`() {
        assertEquals(listOf("0 m", "240 m", "650 m", "1.2 km", "12 km"), listOf(3.0, 238.0, 640.0, 1234.0, 12400.0).map { formatDistance(it, false) })
        assertEquals(listOf("800 ft", "1.2 mi"), listOf(240.0, 1950.0).map { formatDistance(it, true) })
    }

    private val sent = ArrayList<ByteArray>()
    private val bulk = ArrayList<List<ByteArray>>()
    private val cluster = ClusterNavigation(sent::add, bulk::add, stretch = 100)

    /** 20 km of zigzag, which can't be simplified away. */
    private fun longRoute() = Route(
        List(201) { LatLon(59.0 + it * 0.1 * KM, 24.0 + (it % 2) * 0.001) }, route.steps, DoubleArray(201),
    )

    private fun points(chunks: List<ByteArray>) = chunks[0][4].toInt() and 0xFF

    @Test fun `the cluster gets the stretch ahead, and the next before it runs out`() {
        val r = longRoute()
        cluster.follow(r)
        cluster.update(NavState.ON, progress(0.0))
        cluster.update(NavState.ON, progress(500.0))
        assertEquals(1, bulk.size)
        assertEquals(100, points(bulk[0]))
        assertEquals(2, sent.size)
        assertEquals(sent[1][6], bulk[0][0][3]) // guidance names the route it is about

        cluster.update(NavState.ON, progress(0.0).copy(along = r.metres[90]))
        assertEquals(2, bulk.size)
        assertTrue(bulk[1][0][3] != bulk[0][0][3])
        assertEquals(10, sent[2][7].toInt()) // points already passed in the new stretch
    }

    @Test fun `a cluster that reconnects gets the route again, and a stop ends it`() {
        cluster.follow(longRoute())
        cluster.update(NavState.ON, progress(0.0))
        cluster.resend()
        cluster.update(NavState.ON, progress(0.0))
        assertEquals(2, bulk.size)
        cluster.stop()
        cluster.stop()
        cluster.resend()
        assertEquals(4, sent.size)
        assertEquals(NavState.OFF.ordinal, sent[3][3].toInt())
    }
}
