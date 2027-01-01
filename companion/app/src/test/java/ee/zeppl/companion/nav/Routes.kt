package ee.zeppl.companion.nav

/** A kilometre of a degree of latitude, near enough. */
const val KM = 1 / 111.195

/** North 1 km, then right and east 1 km, at a steady 10 m/s. */
fun cornerRoute(): Route {
    val lon = KM / Math.cos(Math.toRadians(59.0))
    val points = listOf(LatLon(59.0, 24.0), LatLon(59.0 + KM, 24.0), LatLon(59.0 + KM, 24.0 + lon))
    return Route(
        points,
        listOf(
            Step(1, Maneuver.RIGHT, 0, "Main", "Turn right onto Main."),
            Step(2, Maneuver.ARRIVE, 0, "", "You have arrived."),
        ),
        doubleArrayOf(0.0, 100.0, 200.0),
    )
}
