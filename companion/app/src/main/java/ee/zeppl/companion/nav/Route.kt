package ee.zeppl.companion.nav

import kotlin.math.cos
import kotlin.math.hypot

data class LatLon(val lat: Double, val lon: Double)

/** Somewhere to go. */
data class Place(val name: String, val detail: String, val at: LatLon)

/** A turn, as the cluster draws it. Mirrors `nav_maneuver_t`; don't reorder. */
enum class Maneuver {
    STRAIGHT, SLIGHT_RIGHT, RIGHT, SHARP_RIGHT, UTURN_RIGHT, UTURN_LEFT, SHARP_LEFT, LEFT, SLIGHT_LEFT,
    ROUNDABOUT, ARRIVE,
}

/** One instruction: what to do at point [at] of the route. */
data class Step(
    val at: Int,
    val maneuver: Maneuver,
    val exit: Int,
    val street: String,
    /** The same in words, for the voice. */
    val say: String,
)

/** A way to the destination. [seconds] is the riding time up to each point. */
class Route(
    val points: List<LatLon>,
    val steps: List<Step>,
    val seconds: DoubleArray,
    /** What [Step.say] is written in; English if the server lacks the one asked for. */
    val language: String = "en",
) {
    /** Metres from the start to each point. */
    val metres = DoubleArray(points.size).also {
        for (i in 1 until points.size) it[i] = it[i - 1] + distance(points[i - 1], points[i])
    }
    val length get() = metres.last()
    val duration get() = seconds.last()
}

private const val M_PER_DEG = 111_195.0

/** Metres east and north from [a] to [b]. Flat, which is fine over a few kilometres. */
internal fun offset(a: LatLon, b: LatLon): Pair<Double, Double> =
    (b.lon - a.lon) * M_PER_DEG * cos(Math.toRadians((a.lat + b.lat) / 2)) to (b.lat - a.lat) * M_PER_DEG

internal fun distance(a: LatLon, b: LatLon): Double = offset(a, b).let { (x, y) -> hypot(x, y) }

/** Degrees clockwise from north. */
internal fun bearing(a: LatLon, b: LatLon): Double =
    offset(a, b).let { (x, y) -> (Math.toDegrees(Math.atan2(x, y)) + 360) % 360 }
