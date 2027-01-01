package ee.zeppl.companion.nav

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class RouteFollowerTest {
    private val route = cornerRoute()
    private val follower = RouteFollower(route)

    private fun at(north: Double, east: Double = 0.0) =
        LatLon(59.0 + north * KM, 24.0 + east * KM / Math.cos(Math.toRadians(59.0)))

    @Test fun `counts down to the turn and then to the end`() {
        val p = follower.update(at(0.4, 0.01), 10.0, 0.0)
        assertEquals(600.0, p.turnMetres, 2.0)
        assertEquals(1600.0, p.leftMetres, 4.0)
        assertEquals(160.0, p.leftSeconds, 1.0)
        assertEquals(Maneuver.RIGHT, p.step.maneuver)
        assertEquals(24.0, p.at.lon, 1e-6)
        assertEquals(0.0, p.bearing, 0.1)
        assertTrue(p.onRoute)

        val q = follower.update(at(1.0, 0.3), 10.0, 90.0)
        assertEquals(Maneuver.ARRIVE, q.step.maneuver)
        assertEquals(700.0, q.turnMetres, 2.0)
        assertEquals(90.0, q.bearing, 0.1)
        assertFalse(q.arrived)
        assertTrue(follower.update(at(1.0, 0.99), 5.0, 90.0).arrived)
    }

    @Test fun `one stray fix is forgiven, three are not`() {
        follower.update(at(0.4), 10.0, 0.0)
        repeat(2) {
            val p = follower.update(at(0.45, 0.2), 10.0, 0.0)
            assertFalse(p.onRoute)
            assertFalse(p.offRoute)
        }
        assertTrue(follower.update(at(0.45, 0.2), 10.0, 0.0).offRoute)
        assertFalse(follower.update(at(0.5), 10.0, 0.0).offRoute)
    }

    @Test fun `riding the wrong way counts as off the route, standing does not`() {
        repeat(3) { assertFalse(follower.update(at(0.4), 0.0, 180.0).offRoute) }
        repeat(2) { follower.update(at(0.4), 10.0, 180.0) }
        assertTrue(follower.update(at(0.4), 10.0, 180.0).offRoute)
    }

    @Test fun `a poor fix gets more room`() {
        follower.update(at(0.4), 10.0, 0.0)
        assertFalse(follower.update(at(0.4, 0.06), 10.0, 0.0).onRoute)
        assertTrue(follower.update(at(0.4, 0.06), 10.0, 0.0, accuracy = 40.0).onRoute)
    }
}
