package ee.zeppl.companion.nav

import ee.zeppl.companion.map.Http
import org.json.JSONObject
import java.net.URLEncoder
import java.util.Locale

/** Addresses and places from Photon, Komoot's free OpenStreetMap search. */
class PlaceSearch(private val get: (String) -> ByteArray = Http::get) {

    /** Blocking. Nearby results come first; the server gets [near] to about a kilometre. */
    fun find(query: String, near: LatLon?): List<Place> {
        val bias = near?.let { String.format(Locale.ROOT, "&lat=%.2f&lon=%.2f", it.lat, it.lon) }.orEmpty()
        val q = URLEncoder.encode(query, "UTF-8")
        return parse(String(get("$HOST/api/?limit=8&q=$q$bias")))
    }

    /** What is at [at], or null. Blocking. */
    fun at(at: LatLon): Place? =
        parse(String(get(String.format(Locale.ROOT, "$HOST/reverse?lat=%.6f&lon=%.6f", at.lat, at.lon))))
            .firstOrNull()?.copy(at = at)

    companion object {
        private const val HOST = "https://photon.komoot.io"

        fun parse(json: String): List<Place> {
            val features = JSONObject(json).getJSONArray("features")
            return List(features.length()) { features.getJSONObject(it) }.mapNotNull { f ->
                val p = f.getJSONObject("properties")
                val at = f.getJSONObject("geometry").getJSONArray("coordinates")
                val street = listOf(p.optString("street"), p.optString("housenumber"))
                    .filter(String::isNotEmpty).joinToString(" ")
                val name = p.optString("name").ifEmpty { street }
                if (name.isEmpty()) return@mapNotNull null
                val detail = listOf(street, p.optString("city").ifEmpty { p.optString("county") }, p.optString("country"))
                    .filter { it.isNotEmpty() && it != name }.distinct().joinToString(", ")
                Place(name, detail, LatLon(at.getDouble(1), at.getDouble(0)))
            }.distinctBy { it.name to it.detail }
        }
    }
}
