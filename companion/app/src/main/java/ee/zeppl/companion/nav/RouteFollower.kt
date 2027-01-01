package ee.zeppl.companion.nav

import kotlin.math.abs
import kotlin.math.hypot

/** Where the rider is on the route. */
data class Progress(
    /** The rider's position moved onto the route, and the route's direction there. */
    val at: LatLon,
    val bearing: Double,
    /** Metres from the start along the route. */
    val along: Double,
    /** The next thing to do, and how far off it is. */
    val step: Step,
    val turnMetres: Double,
    val leftMetres: Double,
    val leftSeconds: Double,
    /** Whether this fix is on the route; [offRoute] only once several were not. */
    val onRoute: Boolean,
    val offRoute: Boolean,
    val arrived: Boolean,
)

/** Follows position fixes along one [route]. Pure; one instance per route. */
class RouteFollower(private val route: Route) {
    private var along = 0.0
    private var started = false
    private var strays = 0

    fun update(at: LatLon, speed: Double, heading: Double?, accuracy: Double = 0.0): Progress {
        // Look only a little behind and ahead of the last position, so a route that
        // crosses itself or comes back along the same road doesn't skip a part.
        val near = if (started) nearest(at, along - 50.0, along + REACH_M) else null
        val hit = near?.takeIf { it.off < OFF_ROUTE_M } ?: nearest(at, 0.0, route.length)
            .takeIf { !started || it.off < OFF_ROUTE_M } ?: near!!
        started = true

        val wrongWay = heading != null && speed > 3.0 && abs(turn(hit.bearing, heading)) > 120.0
        val stray = hit.off > OFF_ROUTE_M + accuracy.coerceAtMost(40.0) || wrongWay
        strays = if (stray) strays + 1 else 0
        if (!stray) along = hit.along

        val left = route.length - along
        val step = route.steps.firstOrNull { route.metres[it.at] > along } ?: route.steps.last()
        return Progress(
            at = hit.at,
            bearing = hit.bearing,
            along = along,
            step = step,
            turnMetres = (route.metres[step.at] - along).coerceAtLeast(0.0),
            leftMetres = left,
            leftSeconds = route.duration - secondsAt(along),
            onRoute = !stray,
            offRoute = strays >= STRAYS,
            arrived = !stray && left < ARRIVED_M,
        )
    }

    private class Hit(val at: LatLon, val bearing: Double, val along: Double, val off: Double)

    private fun nearest(p: LatLon, from: Double, to: Double): Hit {
        var best: Hit? = null
        for (i in 0 until route.points.size - 1) {
            val m = route.metres
            if (m[i + 1] < from || m[i] > to || m[i + 1] == m[i]) continue
            val a = route.points[i]
            val b = route.points[i + 1]
            val (bx, by) = offset(a, b)
            val (px, py) = offset(a, p)
            val t = ((px * bx + py * by) / (bx * bx + by * by)).coerceIn(0.0, 1.0)
            val off = hypot(px - t * bx, py - t * by)
            if (best == null || off < best.off) {
                val at = LatLon(a.lat + (b.lat - a.lat) * t, a.lon + (b.lon - a.lon) * t)
                best = Hit(at, bearing(a, b), m[i] + (m[i + 1] - m[i]) * t, off)
            }
        }
        return best ?: Hit(route.points.last(), 0.0, route.length, distance(p, route.points.last()))
    }

    private fun secondsAt(metres: Double): Double {
        val i = indexAt(route.metres, metres)
        if (i + 1 >= route.points.size) return route.duration
        val span = route.metres[i + 1] - route.metres[i]
        val t = if (span > 0) (metres - route.metres[i]) / span else 0.0
        return route.seconds[i] + (route.seconds[i + 1] - route.seconds[i]) * t
    }

    companion object {
        private const val OFF_ROUTE_M = 35.0
        private const val REACH_M = 1000.0
        private const val STRAYS = 3
        private const val ARRIVED_M = 25.0

        /** The last point at or before [metres]. */
        internal fun indexAt(cumulative: DoubleArray, metres: Double): Int =
            cumulative.binarySearch(metres).let { if (it >= 0) it else -it - 2 }.coerceAtLeast(0)

        /** Degrees from [a] to [b], the short way: -180..180. */
        internal fun turn(a: Double, b: Double): Double = ((b - a) % 360 + 540) % 360 - 180
    }
}
