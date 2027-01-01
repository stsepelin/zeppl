package ee.zeppl.companion.nav

import ee.zeppl.companion.map.Http
import org.json.JSONArray
import org.json.JSONObject
import java.io.IOException

/**
 * Motorcycle routes from the public Valhalla server run by FOSSGIS (at most one
 * request a second; attribution is shown on the map screen). It knows roads, not
 * traffic.
 */
class Router(private val post: (String, String) -> ByteArray = Http::postJson) {

    /** Blocking. [heading] keeps a reroute from starting with a U-turn. */
    fun route(from: LatLon, heading: Int?, to: LatLon, language: String): Route {
        val start = JSONObject().put("lat", from.lat).put("lon", from.lon)
        if (heading != null) start.put("heading", heading).put("heading_tolerance", 60)
        val request = JSONObject()
            .put("locations", JSONArray().put(start).put(JSONObject().put("lat", to.lat).put("lon", to.lon)))
            .put("costing", "motorcycle")
            .put("units", "kilometers")
            .put("language", language)
        return parse(String(post(URL, request.toString())))
    }

    companion object {
        private const val URL = "https://valhalla1.openstreetmap.de/route"

        fun parse(json: String): Route {
            val trip = JSONObject(json).getJSONObject("trip")
            val leg = trip.getJSONArray("legs").getJSONObject(0)
            val points = decode(leg.getString("shape"))
            if (points.size < 2) throw IOException("empty route")
            val maneuvers = leg.getJSONArray("maneuvers").let { a -> List(a.length(), a::getJSONObject) }

            val seconds = DoubleArray(points.size)
            for (m in maneuvers) {
                val from = m.getInt("begin_shape_index")
                val to = m.getInt("end_shape_index")
                // Spread each stretch's time evenly over its length.
                val length = (from until to).sumOf { distance(points[it], points[it + 1]) }
                for (i in from until to) {
                    val share = if (length > 0) distance(points[i], points[i + 1]) / length else 0.0
                    seconds[i + 1] = seconds[i] + m.getDouble("time") * share
                }
            }
            return Route(points, maneuvers.mapNotNull(::step), seconds, trip.optString("language", "en"))
        }

        private fun step(m: JSONObject): Step? {
            val maneuver = when (m.getInt("type")) {
                4, 5, 6 -> Maneuver.ARRIVE
                9, 18, 20, 23, 37 -> Maneuver.SLIGHT_RIGHT
                10 -> Maneuver.RIGHT
                11 -> Maneuver.SHARP_RIGHT
                12 -> Maneuver.UTURN_RIGHT
                13 -> Maneuver.UTURN_LEFT
                14 -> Maneuver.SHARP_LEFT
                15 -> Maneuver.LEFT
                16, 19, 21, 24, 38 -> Maneuver.SLIGHT_LEFT
                26 -> Maneuver.ROUNDABOUT
                8, 17, 22, 25, 28, 29 -> Maneuver.STRAIGHT
                // Setting off, a road changing its name, leaving a roundabout: nothing to do.
                else -> return null
            }
            val street = sequenceOf("street_names", "begin_street_names")
                .mapNotNull { m.optJSONArray(it)?.optString(0) }.firstOrNull { it.isNotEmpty() }
                ?: m.optJSONObject("sign")?.optJSONArray("exit_toward_elements")
                    ?.optJSONObject(0)?.optString("text").orEmpty()
            return Step(
                at = m.getInt("begin_shape_index"),
                maneuver = maneuver,
                exit = m.optInt("roundabout_exit_count"),
                street = street,
                say = m.optString("verbal_pre_transition_instruction").ifEmpty { m.optString("instruction") },
            )
        }

        /** Google's polyline format with 6 decimals. */
        internal fun decode(s: String): List<LatLon> {
            val out = ArrayList<LatLon>()
            var i = 0
            fun next(): Int {
                var v = 0
                var shift = 0
                do {
                    val c = s[i++].code - 63
                    v = v or ((c and 0x1F) shl shift)
                    shift += 5
                } while (c >= 0x20)
                return (v shr 1) xor -(v and 1)
            }
            var lat = 0
            var lon = 0
            while (i < s.length) {
                lat += next()
                lon += next()
                out += LatLon(lat / 1e6, lon / 1e6)
            }
            return out
        }
    }
}
